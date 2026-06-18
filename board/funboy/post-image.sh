#!/bin/sh
# Generate boot.scr from boot.cmd for U-Boot

BOARD_DIR="$(dirname $0)"
MKIMAGE="${HOST_DIR}/bin/mkimage"

"${MKIMAGE}" -C none -A arm -T script -d "${BOARD_DIR}/boot.cmd" "${BINARIES_DIR}/boot.scr"
