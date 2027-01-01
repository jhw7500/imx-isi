#!/bin/bash
# 프레임 완료 인터럽트와 버퍼 반환이 겹쳐도 캡처 버퍼를 잃지 않는지 PC 에서 본다. SDK 와 보드는 필요 없다.
# CAP_SRC 로 다른 판의 imx8-isi-cap.c 를 넣어 비교할 수 있다.
set -eu

DIR=$(cd "$(dirname "$0")" && pwd)
SRC=${CAP_SRC:-$DIR/../isi/imx8-isi-cap.c}
TMP=$(mktemp -d)
trap 'rm -rf "$TMP"' EXIT

for name in mxc_isi_cap_frame_write_done cap_vb2_buffer_queue; do
    awk -v name="$name" '
        $0 ~ "^(static )?void " name "\\(" { on = 1; found++ }
        on { print }
        on && /^}/ { on = 0 }
        END { exit found == 1 ? 0 : 1 }
    ' "$SRC" >> "$TMP/driver.inc" || { echo "$SRC 에서 $name 을 찾지 못했다" >&2; exit 2; }
done

"${CC:-gcc}" -std=gnu11 -Wall -Werror -O1 -fno-strict-aliasing -I "$TMP" -o "$TMP/test" "$DIR/cap_list_lock_test.c"
"$TMP/test"
