# imx-isi 작업 지침

i.MX8MP ISI 캡처 드라이버를 외부 모듈(`imx8_isi_ext.ko`)로 만든 저장소. 사용법은 `README.md`.

## 소스
- 원본은 보드 커널 트리의 `drivers/staging/media/imx/`다. NXP 원본 그대로가 아니라 `isi/imx8-common.h`의 `ISI_2K`, `ISI_4K`가 이미 바뀐 상태다.
- 처음 가져온 커밋 `850d042`는 그대로 두고, 변경은 그 뒤 커밋으로만 남긴다.
- 원본과 동작이 다른 곳은 Y/U/V 패닉 인터럽트를 켜지 않는 것과 프레임 완료 처리에서 `isi_cap->slock`도 잡는 것이다. 더 바꾸면 `README.md`의 표에 적는다.
- `compatible`과 드라이버 이름의 `-ext`를 유지한다. `compatible`을 바꾸면 pim-package-jhw의 dtb(`tools/make_isi_dtbs.sh`)를, 드라이버 이름을 바꾸면 `cam_recovery_actions.sh`를 함께 고쳐야 한다.

## 빌드와 배포
- `.env.example`을 `.env`로 복사해 채우고 `./make-for-imx8`을 실행한다. `.env`와 PC의 경로는 커밋하지 않는다.
- CI가 없다. 커밋 전에 로컬 크로스 빌드가 경고 없이 끝나는지 확인한다.
- **제품에 넣을 `.ko`에는 PC 작업 경로가 없어야 한다.** `strings <파일> | grep -c /home/`가 0인지 본다. `README.md` 절차대로 `/home` 아래에서 빌드하면 경로가 남는다. 2026-12-23 배포본은 컨테이너 안의 `/usr/src/imx-isi`에서 빌드했다. 커널 트리 경로(`/tmp/work/`)는 남아도 된다.
- 복사 전에 커밋하고 깨끗한 작업 폴더에서 다시 빌드한다.
- `update_bin.sh`는 사용자 승인 뒤에 `--pim-dir <작업 worktree>`를 붙여 실행한다.
- 모듈은 커널 버전에 묶인다. 커널이 바뀌면 그 커널로 다시 빌드한다.

## 장비
- 보드를 쓰기 전에 점유를 확인한다. 장기 녹화나 시험 중인 보드는 건드리지 않는다.
- 다른 원격 저장소로 push하는 일은 매번 승인받는다.
