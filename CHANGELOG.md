# Changelog

## [Unreleased]

### Fixed
- isi: 프레임 완료 인터럽트와 버퍼 반환이 겹칠 때 캡처 버퍼를 잃을 수 있던 문제를 고친다(#3). 버퍼 세 장 중 한 장을
  잃으면 그 ISI 로 들어오는 프레임의 3분의 1이 버려지고, 모두 잃으면 프레임이 멈췄다.
  `tests/cap_list_lock_test.sh` 로 확인한다.
- `update_bin.sh`: HEAD 의 소스로 만들지 않은 `.ko` 를 pim-package 로 복사하고 HEAD 를 출처로 적던 문제를 고친다.
  빌드 소스에 커밋하지 않은 변경이 있거나 산출물이 소스보다 새것이 아니면 복사하기 전에 멈춘다.

### Changed
- isi: Y/U/V 버퍼 패닉 인터럽트를 켜지 않는다. 내장 드라이버로는 4채널 FHD 30 에서 ISI 당 초당 약 9천 번
  나던 인터럽트다(pim-package-jhw#287).

### Added
- linux-imx `drivers/staging/media/imx` ISI 드라이버 원본 가져오기(`isi/UPSTREAM.md`).
- 내장 드라이버와 함께 등록되는 외부 모듈 `imx8_isi_ext.ko`: compatible `cantops,…-ext`,
  플랫폼 드라이버 `mxc-isi-ext`·`isi-capture-ext`·`isi-m2m-ext`.
- Yocto SDK 외부 모듈 빌드(`make-for-imx8`)와 pim-package 배포(`update_bin.sh`).
