# imx-isi — i.MX8MP ISI 캡처 커널 드라이버 외부 모듈

linux-imx `drivers/staging/media/imx/` 의 ISI 드라이버(core·capture·m2m)를 고쳐서, 보드 커널 이미지를
바꾸지 않고 배포하기 위한 저장소다. 원본을 그대로 가져온 커밋에서 시작하고, 모든 변경은 그 뒤의 커밋으로만 남긴다.

## 구성

| 경로 | 내용 |
|---|---|
| `isi/` | ISI core·capture·m2m 드라이버를 한 모듈(`imx8_isi_ext.ko`)로 묶은 것. 원본 출처는 `isi/UPSTREAM.md` |
| `make-for-imx8` | Yocto SDK 환경을 올리고 외부 모듈을 빌드한다(imx-hantro·max9296 의 같은 이름 스크립트와 같은 방식) |
| `update_bin.sh` | `.ko` 를 `../pim-package-jhw/dist/pim/opt/pim/driver/` 로 복사하고 바이너리 매니페스트를 갱신한다 |

## 원본 대비 변경

`git log --oneline 850d042..` 로 본다. 850d042 는 원본을 그대로 가져온 커밋이다.

| 커밋 | 내용 |
|---|---|
| `bb47d14` | 외부 모듈로 바꾸고 Y/U/V 버퍼 패닉 인터럽트를 켜지 않는다. 내장 드라이버로는 4채널 FHD 30 에서 이 인터럽트가 ISI 당 초당 약 9천 번 난다([pim-package-jhw#287](https://github.com/jhw7500/pim-package-jhw/issues/287)) |
| [#3](https://github.com/jhw7500/imx-isi/issues/3) 수정 | 프레임 완료 처리(`mxc_isi_cap_frame_write_done()`)도 `isi_cap->slock` 을 잡는다. 원본은 캡처 버퍼 목록을 인터럽트와 버퍼 반환이 서로 다른 잠금으로 고쳐, 둘이 겹치면 버퍼를 잃을 수 있다 |

캡처 버퍼 목록의 시험은 `bash tests/cap_list_lock_test.sh` 로 돌린다(gcc 만 있으면 되고 SDK 와 보드는 필요 없다).

## 내장 드라이버와의 관계

보드 커널은 ISI 드라이버를 내장(`CONFIG_IMX8_ISI_*=y`)하고 있다. 이 모듈은 이름이 다른 드라이버로 내장 드라이버와 함께
등록되고, 장치 트리 노드의 compatible 이 `-ext` 이름일 때만 그 노드에 붙는다.

| 항목 | 내장 | 이 모듈 |
|---|---|---|
| 플랫폼 드라이버 | `mxc-isi`, `isi-capture`, `isi-m2m` | `mxc-isi-ext`, `isi-capture-ext`, `isi-m2m-ext` |
| compatible | `fsl,imx8mp-isi`, `fsl,imx8mn-isi`, `fsl,imx8-isi`, `imx-isi-capture`, `imx-isi-m2m` | `cantops,imx8mp-isi-ext`, `cantops,imx8mn-isi-ext`, `cantops,imx8-isi-ext`, `cantops,imx-isi-capture-ext`, `cantops,imx-isi-m2m-ext` |

- 이 모듈을 쓰려면 ISI 노드의 compatible 을 `-ext` 이름으로 바꾼 dtb 로 부팅한다. 그런 dtb 에서 이 모듈이 없으면
  ISI 노드에 붙을 드라이버가 없다.
- sysfs 의 드라이버 이름으로 unbind·bind 하는 스크립트(예: 하드 리셋)는 `-ext` 이름을 써야 한다.
- 모듈은 kernel.release 에 묶인다(vermagic·modversions). 커널 이미지가 바뀌면 그 커널 트리로 다시 빌드한다.

## 빌드와 배포

```bash
cp .env.example .env    # SDK·커널 트리 경로를 채운다
./make-for-imx8         # isi/imx8_isi_ext.ko
./update_bin.sh         # pim-package 로 복사 + 매니페스트 갱신
```

| 변수 | 무엇인가 |
|---|---|
| `SDK_LOC`, `SDK_NAME` | Yocto SDK 위치와 타깃(`environment-setup-${SDK_NAME}`) |
| `KERNEL_SRC` | 보드 커널과 같은 kernel.release 로 빌드된 커널 소스 트리 |
| `KBUILD_OUTPUT` | 소스와 빌드가 나뉜 트리의 빌드 디렉터리(`.config` 가 있는 쪽) |
| `PIM_PACKAGE_DIR` | pim-package 저장소 위치(비우면 `../pim-package-jhw`) |

환경변수가 `.env` 보다 우선한다.

`update_bin.sh` 는 매니페스트에 이미 등록된 경로만 갱신한다. 처음 들일 때는 pim-package 쪽에서
항목을 먼저 만든다. 항목이 없으면 복사하기 전에 멈춘다(`--no-manifest` 는 복사만 한다).

매니페스트에는 이 저장소의 HEAD 가 출처로 적힌다. 그래서 HEAD 의 소스로 빌드했다고 볼 수 없는 `.ko` 는 복사하기
전에 막는다. 빌드에 들어가는 파일에 커밋하지 않은 변경이 있으면 커밋하라고 알리고, `.ko` 가 그 파일들보다 새것이
아니면 다시 빌드하는 명령을 알린다. 배포 트리의 파일과 내용이 같고 매니페스트에도 그 SHA-256 이 있으면 출처를 다시
적지 않으므로 확인하지 않는다.

기준은 파일 시각이라, 다른 곳에서 빌드해 옮긴 파일이나 빌드하는 중에 고친 소스는 가려내지 못한다.
시험은 `bash tests/update_bin_stale_test.sh` 로 돌린다(SDK 와 보드는 필요 없다).

## 라이선스

원본 머리말 그대로 GPL-2.0 이다(`Copyright 2019-2020 NXP`, `Copyright (c) 2019 NXP Semiconductor`).
