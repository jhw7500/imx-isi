/*
 * 프레임 완료 인터럽트와 버퍼 반환이 겹쳐도 캡처 버퍼를 잃지 않는지 본다.
 * cap_list_lock_test.sh 가 드라이버에서 잘라 낸 두 함수를 그대로 실행한다. 커널 쪽은 이 시험에 필요한 만큼만 흉내 낸다.
 *
 * 버퍼를 목록에 넣는 도중의 한 지점(at)에서 "다른 CPU"의 인터럽트를 실행한다. 그때 이미 잡힌 잠금을 인터럽트가
 * 잡으려 하면 실제로는 그 자리에서 기다리므로, 잠금이 풀린 뒤에 처음부터 다시 실행한다.
 */
#include <setjmp.h>
#include <stdbool.h>
#include <stddef.h>
#include <stdio.h>
#include <stdlib.h>
#include <sys/wait.h>
#include <unistd.h>

#define BUFS 3		/* 캡처 버퍼 수 */
#define FRAMES 30	/* 겹친 뒤에 더 돌리는 프레임 수 */
#define STEPS 5		/* list_add_tail() 안에서 인터럽트를 넣는 지점 수 */

static void step(void);

/* include/linux/list.h 와 같은 순서로 고친다. step() 은 인터럽트가 끼어들 수 있는 지점이다. */
struct list_head { struct list_head *next, *prev; };

#define container_of(p, type, member) ((type *)((char *)(p) - offsetof(type, member)))
#define list_first_entry(head, type, member) container_of((head)->next, type, member)

static void INIT_LIST_HEAD(struct list_head *h) { h->next = h->prev = h; }
static bool list_empty(const struct list_head *h) { return h->next == h; }

static void list_add_tail(struct list_head *new, struct list_head *head)
{
	struct list_head *prev = head->prev;

	step();
	head->prev = new;
	step();
	new->next = head;
	step();
	new->prev = prev;
	step();
	prev->next = new;
	step();
}

static void list_del_init(struct list_head *e)
{
	e->next->prev = e->prev;
	e->prev->next = e->next;
	INIT_LIST_HEAD(e);
}

static void list_move_tail(struct list_head *e, struct list_head *head)
{
	e->next->prev = e->prev;
	e->prev->next = e->next;
	list_add_tail(e, head);
}

/* 드라이버 함수가 쓰는 자료형과 함수 */
enum { MXC_ISI_BUF1, MXC_ISI_BUF2 };
enum { VB2_BUF_STATE_ACTIVE, VB2_BUF_STATE_DONE };

typedef struct { bool held; } spinlock_t;
struct device { int unused; };
struct platform_device { struct device dev; };
struct vb2_queue { void *drv_priv; };
struct vb2_buffer { struct vb2_queue *vb2_queue; unsigned long long timestamp; int state; };
struct vb2_v4l2_buffer { struct vb2_buffer vb2_buf; unsigned int sequence; };
struct mxc_isi_buffer { struct vb2_v4l2_buffer v4l2_buf; struct list_head list; int id; bool discard; };
struct mxc_isi_fmt { int mdataplanes; };
struct mxc_isi_frame { struct mxc_isi_fmt *fmt; };
struct mxc_isi_cap_dev {
	struct platform_device *pdev;
	struct list_head out_pending, out_active, out_discard;
	struct mxc_isi_frame dst_f;
	unsigned int frame_count;
	spinlock_t slock;
};
struct mxc_isi_dev { struct mxc_isi_cap_dev *isi_cap; unsigned int status; };

#define to_vb2_v4l2_buffer(vb) container_of(vb, struct vb2_v4l2_buffer, vb2_buf)
#define to_isi_buffer(v) container_of(v, struct mxc_isi_buffer, v4l2_buf)
#define vb2_get_drv_priv(q) ((q)->drv_priv)
#define dev_warn(dev, ...) ((void)(dev))
#define dev_dbg(dev, ...) ((void)(dev))
#define ktime_get_ns() 0
#define mxc_isi_channel_set_outbuf(isi, buf) ((void)(isi), (void)(buf))
#define mxc_isi_update_buf_paddr(buf, planes) ((void)(buf), (void)(planes))
#define is_buf_active(isi, n) ((isi)->status == (unsigned int)(n))

static jmp_buf spinning;
static bool in_irq, queueing, waiting;
static int at, point;

static void interrupt(void);

static void spin_lock(spinlock_t *l)
{
	if (l->held) {
		if (!in_irq)
			abort();
		longjmp(spinning, 1);
	}
	l->held = true;
}

static void spin_unlock(spinlock_t *l)
{
	l->held = false;
	if (waiting && !in_irq) {
		waiting = false;
		interrupt();
	}
}

#define spin_lock_irqsave(l, flags) ((flags) = 0, spin_lock(l))
#define spin_unlock_irqrestore(l, flags) ((void)(flags), spin_unlock(l))

static struct mxc_isi_buffer *app[BUFS];	/* 앱이 들고 있는 버퍼 */
static int held, done;

static void vb2_buffer_done(struct vb2_buffer *vb2, int state)
{
	struct mxc_isi_buffer *buf = to_isi_buffer(to_vb2_v4l2_buffer(vb2));

	(void)state;
	if (held == BUFS)
		abort();
	app[held++] = buf;
	done++;
}

#include "driver.inc"

static struct platform_device pdev;
static struct mxc_isi_fmt fmt = { 1 };
static struct mxc_isi_cap_dev cap;
static struct mxc_isi_dev isi = { .isi_cap = &cap };
static struct vb2_queue queue = { &cap };
static struct mxc_isi_buffer bufs[BUFS], discard[2];

static void interrupt(void)
{
	in_irq = true;
	if (setjmp(spinning))
		waiting = true;
	else
		mxc_isi_cap_frame_write_done(&isi);
	in_irq = false;
}

static void step(void)
{
	if (queueing && !in_irq && point++ == at)
		interrupt();
}

/* 앱이 가장 오래 들고 있던 버퍼를 돌려준다. where 가 0 이상이면 그 지점에서 인터럽트가 겹친다. */
static void give_back(int where)
{
	struct mxc_isi_buffer *buf = app[0];
	int i;

	held--;
	for (i = 0; i < held; i++)
		app[i] = app[i + 1];
	at = where;
	point = 0;
	queueing = true;
	cap_vb2_buffer_queue(&buf->v4l2_buf.vb2_buf);
	queueing = false;
}

/* cap_vb2_start_streaming() 이 끝난 상태 */
static void start(void)
{
	int i;

	cap.pdev = &pdev;
	cap.dst_f.fmt = &fmt;
	INIT_LIST_HEAD(&cap.out_pending);
	INIT_LIST_HEAD(&cap.out_active);
	INIT_LIST_HEAD(&cap.out_discard);
	discard[0].discard = discard[1].discard = true;
	list_add_tail(&discard[0].list, &cap.out_active);
	list_add_tail(&bufs[0].list, &cap.out_active);
	for (i = 1; i < BUFS; i++)
		list_add_tail(&bufs[i].list, &cap.out_pending);
	list_add_tail(&discard[1].list, &cap.out_discard);
	for (i = 0; i < BUFS; i++)
		bufs[i].v4l2_buf.vb2_buf.vb2_queue = &queue;
}

/*
 * hold 프레임 동안 버퍼를 돌려주지 않다가 모두 돌려주고, 그중 nth 번째를 넣을 때 where 지점에서 겹친다.
 * 그 뒤 앱이 바로바로 돌려주면 세 버퍼가 모두 돌아 프레임마다 하나씩 나와야 한다. 나온 수를 돌려준다.
 */
static int frames_after_overlap(int hold, int nth, int where)
{
	int i, n;

	start();
	for (i = 0; i < hold; i++)
		interrupt();
	n = held;
	for (i = 0; i < n; i++)
		give_back(i == nth ? where : -1);
	while (held)
		give_back(-1);
	/* 겹치기 전에 이미 버리기로 한 프레임은 이 세 번에 지나간다 */
	for (i = 0; i < 3; i++) {
		interrupt();
		while (held)
			give_back(-1);
	}
	done = 0;
	for (i = 0; i < FRAMES; i++) {
		interrupt();
		while (held)
			give_back(-1);
	}
	return done;
}

/* 프레임 완료 처리가 끝나는 다섯 갈래에서 잠금이 풀리는지 본다 */
static bool lock_released(int path)
{
	start();
	switch (path) {
	case 0:		/* 쓰고 있는 버퍼가 없다 */
		INIT_LIST_HEAD(&cap.out_active);
		break;
	case 1:		/* ISI 가 알린 버퍼와 번호가 다르다 */
		isi.status = 1;
		discard[0].id = MXC_ISI_BUF1;
		break;
	case 2:		/* 다음에 쓸 버퍼가 하나도 없다 */
		INIT_LIST_HEAD(&cap.out_active);
		list_add_tail(&bufs[0].list, &cap.out_active);
		INIT_LIST_HEAD(&cap.out_discard);
		/* fall through */
	case 3:		/* 대기 버퍼가 없어 다음 프레임을 버린다 */
		INIT_LIST_HEAD(&cap.out_pending);
		break;
	default:	/* 대기 버퍼를 다음에 쓴다 */
		break;
	}
	interrupt();
	return !cap.slock.held;
}

/* 목록이 깨지면 엉뚱한 메모리를 건드릴 수 있어 경우마다 따로 실행한다 */
static bool run(int kind, int a, int b, int c)
{
	int status;
	pid_t pid;

	fflush(stdout);
	pid = fork();
	if (pid == 0) {
		alarm(5);
		_exit(kind ? !lock_released(a) : frames_after_overlap(a, b, c) != FRAMES);
	}
	return pid > 0 && waitpid(pid, &status, 0) == pid && WIFEXITED(status) && WEXITSTATUS(status) == 0;
}

int main(void)
{
	int hold, nth, where, path, checks = 0, failures = 0;

	for (hold = 2; hold <= 4; hold++)
		for (nth = 0; nth < hold - 1; nth++)
			for (where = -1; where < STEPS; where++) {
				checks++;
				if (run(0, hold, nth, where))
					continue;
				failures++;
				printf("FAIL: %d프레임 늦게 돌려준 %d번째 버퍼, 지점 %d: 프레임이 비거나 멈춘다\n",
				       hold, nth + 1, where);
			}
	for (path = 0; path < 5; path++) {
		checks++;
		if (run(1, path, 0, 0))
			continue;
		failures++;
		printf("FAIL: 갈래 %d: 잠금을 풀지 않고 끝난다\n", path);
	}
	printf("%d checks, %d failures\n", checks, failures);
	return failures != 0;
}
