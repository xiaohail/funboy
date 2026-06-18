setenv fdt_high 0xffffffff
setenv initrd_high 0xffffffff
setenv bootargs console=ttyS0,115200 root=/dev/mmcblk0p1 rootwait rw logo.nologo fbcon=map:1 vt.global_cursor_default=0
ext4load mmc 0:1 0x41800000 /boot/zImage
ext4load mmc 0:1 0x41000000 /boot/sun8i-a33-funboy-40a.dtb
bootz 0x41800000 - 0x41000000
