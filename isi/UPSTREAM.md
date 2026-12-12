# isi 원본 출처

이 디렉터리의 `imx8-*.c`·`imx8-*.h` 일곱 파일은 NXP linux-imx 커널 트리의
`drivers/staging/media/imx/` 에서 **그대로** 복사한 것으로 시작한다(이 저장소 첫 커밋).
그 뒤의 변경은 모두 이 저장소의 커밋으로만 들어간다. 원본과의 차이는 `git log -p isi/` 로 본다.

## 가져온 트리 (2026-12-12)

| 항목 | 값 |
|---|---|
| 트리 | Yocto devtool 작업 공간 `workspace/sources/linux-imx` (브랜치 `lf-5.10.y`, NXP 원격 `https://source.codeaurora.org/external/imx/linux-imx.git`) |
| 그 트리 HEAD | `e002bd363671fb43269987a4b08ca2ecb082ebaa` |
| 이 일곱 파일을 마지막으로 바꾼 커밋 | `51e1d0ddb1d0` (2023-01-08) |
| 빌드 출력의 kernel.release | `5.10.35-lts-5.10.y+g2fce14defc04` |
| 커널 설정 | `CONFIG_IMX8_ISI_HW=y`, `CONFIG_IMX8_ISI_CORE=y`, `CONFIG_IMX8_ISI_CAPTURE=y`, `CONFIG_IMX8_ISI_M2M=y` (커널 내장) |

## 원본 파일 SHA-256

| 파일 | SHA-256 |
|---|---|
| `imx8-isi-core.c` | `14367cab204d607e6227d8bc972d701ab375d78e45a6a4159181aef191bb36b6` |
| `imx8-isi-hw.c` | `0bbd5b50cc7d7b02277522e167287d77846a3d4a3e54572e3d7e248638598358` |
| `imx8-isi-cap.c` | `0c47e157a25c826dfdb9aa0982e9c256664feeaba45c111aad8a0a384db3fea4` |
| `imx8-isi-m2m.c` | `dc90b8635730a9cda38ff2544b4b5d4519851709931fcfaef931924db30806fa` |
| `imx8-isi-core.h` | `45f9837e7def964ec295a4ea219430eacf1e8e69a249081a98a5533d28bf0710` |
| `imx8-isi-hw.h` | `f39e6245f64187eabe25be86029881cc97840abe595c1bd71216ae7b8d743abb` |
| `imx8-common.h` | `4e1373305fe9469d7c6a1b93c217e836a2b7187ee552d79b7399c2bf15411c07` |

## 라이선스

원본 머리말 그대로 GPL-2.0 이다(`Copyright 2019-2020 NXP`, `Copyright (c) 2019 NXP Semiconductor`). 이 저장소의 변경도 같은 조건을 따른다.
