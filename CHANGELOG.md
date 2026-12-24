# Changelog

## [Unreleased]

### Fixed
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
