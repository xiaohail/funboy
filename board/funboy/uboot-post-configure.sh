#!/bin/bash
# Post-configure hook for U-Boot

UBOOT_DIR="$1"
LINUX_DTS_DIR=/output/build/linux-6.12.19/arch/arm/boot/dts/allwinner
UBOOT_DTS_DIR="$UBOOT_DIR/arch/arm/dts"

# Copy DTS include files from kernel tree (needed by sun8i-a33-funboy.dts)
if [ -d "$LINUX_DTS_DIR" ]; then
    for inc in sun8i-a33.dtsi sun8i-a23-a33.dtsi sunxi-common-regulators.dtsi axp223.dtsi; do
        if [ -f "$LINUX_DTS_DIR/$inc" ]; then
            cp "$LINUX_DTS_DIR/$inc" "$UBOOT_DTS_DIR/$inc"
            echo "Copied $inc to U-Boot dts/"
        fi
    done
    # Also copy dt-bindings if needed
    mkdir -p "$UBOOT_DTS_DIR/dt-bindings"
    cp -r /output/build/linux-6.12.19/include/dt-bindings/* "$UBOOT_DTS_DIR/dt-bindings/" 2>/dev/null || true
else
    echo "WARNING: Linux DTS dir not found at $LINUX_DTS_DIR"
fi

# Force ST7701 config option
if grep -q "CONFIG_VIDEO_LCD_ST7701_FUNBOY=y" "$UBOOT_DIR/.config" 2>/dev/null; then
    echo "ST7701 already in .config"
else
    echo "CONFIG_VIDEO_LCD_ST7701_FUNBOY=y" >> "$UBOOT_DIR/.config"
    echo "Forced ST7701 into .config"
fi
