# Changelog

## [Unreleased]

### Changed
- isi: Y/U/V 버퍼 패닉 인터럽트를 켜지 않는다. 내장 드라이버로는 4채널 FHD 30 에서 ISI 당 초당 약 9천 번
  나던 인터럽트다(pim-package-jhw#287).

### Added
- linux-imx `drivers/staging/media/imx` ISI 드라이버 원본 가져오기(`isi/UPSTREAM.md`).
- 내장 드라이버와 함께 등록되는 외부 모듈 `imx8_isi_ext.ko`: compatible `cantops,…-ext`,
  플랫폼 드라이버 `mxc-isi-ext`·`isi-capture-ext`·`isi-m2m-ext`.
- Yocto SDK 외부 모듈 빌드(`make-for-imx8`)와 pim-package 배포(`update_bin.sh`).
