#!/bin/bash
# Post-configure hook: add ST7701S init code to U-Boot sunxi board
BOARD_C="$1/board/sunxi/board.c"
[ ! -f "$BOARD_C" ] && { echo "ERROR: $BOARD_C not found"; exit 1; }
grep -q 'funboy_st7701_init' "$BOARD_C" 2>/dev/null && { echo "ST7701S init already added"; exit 0; }

echo "Adding ST7701S init to $BOARD_C..."

python3 - "$BOARD_C" << 'PYEOF'
import sys

board_c = sys.argv[1]
with open(board_c, 'r') as f:
    content = f.read()

st7701_code = r'''
/* === Funboy ST7701S SPI bit-bang init === */
#include <asm/io.h>

#define PG_CFG0  (SUNXI_PIO_BASE + 0xCC)
#define PG_CFG1  (SUNXI_PIO_BASE + 0xD0)
#define PG_DAT   (SUNXI_PIO_BASE + 0xD8)
#define PH_CFG0  (SUNXI_PIO_BASE + 0xFC)
#define PH_DAT   (SUNXI_PIO_BASE + 0x100)

static void st7701_gpio_set(u32 reg, int bit, int val)
{
	u32 v = readl(reg);
	if (val) v |= (1 << bit); else v &= ~(1 << bit);
	writel(v, reg);
}

static void st7701_spi_byte(u8 data)
{
	int i;
	for (i = 7; i >= 0; i--) {
		st7701_gpio_set(PG_DAT, 7, 0);
		udelay(5);
		st7701_gpio_set(PG_DAT, 6, (data >> i) & 1);
		udelay(5);
		st7701_gpio_set(PG_DAT, 7, 1);
		udelay(5);
	}
}

static void st7701_cmd(u8 cmd, const u8 *data, int len)
{
	int i;
	st7701_gpio_set(PG_DAT, 10, 0);
	udelay(5);
	st7701_spi_byte(0x02);
	st7701_spi_byte(0x00);
	st7701_spi_byte(cmd);
	for (i = 0; i < len; i++) st7701_spi_byte(data[i]);
	st7701_gpio_set(PG_DAT, 10, 1);
	udelay(5);
}

static void st7701_bk(int bank)
{
	u8 d[5];
	if (bank == 0) { memset(d, 0xFF, 5); }
	else { d[0]=0x77; d[1]=0x01; d[2]=0x00; d[3]=0x00; d[4]=(u8)bank; }
	st7701_cmd(0xFF, d, 5);
}

static void funboy_st7701_init(void)
{
	u8 d[16];
	u32 v;
	/* PG6,PG7 output */
	v = readl(PG_CFG0);
	v &= ~(0x7FFF << 24); v |= (0x124 << 24);
	writel(v, PG_CFG0);
	/* PG10 output */
	v = readl(PG_CFG1);
	v &= ~(0x7 << 8); v |= (0x1 << 8);
	writel(v, PG_CFG1);
	/* PH1 output */
	v = readl(PH_CFG0);
	v &= ~(0x7 << 4); v |= (0x1 << 4);
	writel(v, PH_CFG0);

	st7701_gpio_set(PG_DAT, 10, 1);
	st7701_gpio_set(PG_DAT, 7, 0);

	/* Reset */
	st7701_gpio_set(PH_DAT, 1, 1); mdelay(10);
	st7701_gpio_set(PH_DAT, 1, 0); mdelay(10);
	st7701_gpio_set(PH_DAT, 1, 1); mdelay(120);

	/* GIP */
	st7701_bk(3);
	d[0]=0x08; st7701_cmd(0xEF, d, 1);
	st7701_bk(0);
	d[0]=0x02; d[1]=0x02; d[2]=0x00; st7701_cmd(0xC3, d, 3);
	d[0]=0x08; st7701_cmd(0xCD, d, 1);
	d[0]=0x00; d[1]=0x1B; d[2]=0x02; st7701_cmd(0xE0, d, 3);
	d[0]=0x08; d[1]=0xA0; d[2]=0x00; d[3]=0x00; d[4]=0x07; d[5]=0xA0;
	d[6]=0x00; d[7]=0x00; d[8]=0x00; d[9]=0x44; d[10]=0x44;
	st7701_cmd(0xE1, d, 11);
	d[0]=0x11; d[1]=0x11; d[2]=0x44; d[3]=0x44; d[4]=0xED; d[5]=0xA0;
	d[6]=0x00; d[7]=0x00; d[8]=0xEC; d[9]=0xA0; d[10]=0x00; d[11]=0x00;
	st7701_cmd(0xE2, d, 12);
	d[0]=0x00; d[1]=0x00; d[2]=0x11; d[3]=0x11; st7701_cmd(0xE3, d, 4);
	d[0]=0x44; d[1]=0x44; st7701_cmd(0xE4, d, 2);
	d[0]=0x0A; d[1]=0xE9; d[2]=0xD8; d[3]=0xA0; d[4]=0x0C; d[5]=0xEB;
	d[6]=0xD8; d[7]=0xA0; d[8]=0x0E; d[9]=0xED; d[10]=0xD8; d[11]=0xA0;
	d[12]=0x10; d[13]=0xEF; d[14]=0xD8; d[15]=0xA0;
	st7701_cmd(0xE5, d, 16);
	d[0]=0x00; d[1]=0x00; d[2]=0x11; d[3]=0x11; st7701_cmd(0xE6, d, 4);
	d[0]=0x44; d[1]=0x44; st7701_cmd(0xE7, d, 2);
	d[0]=0x09; d[1]=0xE8; d[2]=0xD8; d[3]=0xA0; d[4]=0x0B; d[5]=0xEA;
	d[6]=0xD8; d[7]=0xA0; d[8]=0x0D; d[9]=0xEC; d[10]=0xD8; d[11]=0xA0;
	d[12]=0x0F; d[13]=0xEE; d[14]=0xD8; d[15]=0xA0;
	st7701_cmd(0xE8, d, 16);
	d[0]=0x02; d[1]=0x00; d[2]=0xE4; d[3]=0xE4; d[4]=0x88;
	d[5]=0x00; d[6]=0x40; st7701_cmd(0xEB, d, 7);
	d[0]=0x3C; d[1]=0x00; st7701_cmd(0xEC, d, 2);
	d[0]=0xAB; d[1]=0x89; d[2]=0x76; d[3]=0x54; d[4]=0x02;
	d[5]=0xFF; d[6]=0xFF; d[7]=0xFF; d[8]=0xFF; d[9]=0xFF;
	d[10]=0xFF; d[11]=0x20; d[12]=0x45; d[13]=0x67; d[14]=0x98; d[15]=0xBA;
	st7701_cmd(0xED, d, 16);
	d[0]=0x10; d[1]=0x0D; d[2]=0x04; d[3]=0x08; d[4]=0x3F; d[5]=0x1F;
	st7701_cmd(0xEF, d, 6);

	st7701_bk(0);
	d[0]=0x66; st7701_cmd(0x3A, d, 1);
	st7701_bk(0);
	d[0]=0x00; d[1]=0x0E; st7701_cmd(0xE8, d, 2);
	st7701_bk(0);
	d[0]=0x00; d[1]=0x0C; st7701_cmd(0xE8, d, 2);
	mdelay(10);
	d[0]=0x00; d[1]=0x00; st7701_cmd(0xE8, d, 2);

	st7701_cmd(0x35, NULL, 0);
	d[0]=0x08; st7701_cmd(0x36, d, 1);
	st7701_cmd(0x21, NULL, 0);
	st7701_cmd(0x11, NULL, 0); mdelay(120);
	st7701_cmd(0x29, NULL, 0); mdelay(20);

	puts("ST7701S: panel initialized\n");
}
/* === End ST7701S init === */
'''

marker = 'int board_late_init(void)'
if marker not in content:
	print('ERROR: board_late_init not found in ' + board_c)
	sys.exit(1)

content = content.replace(marker, st7701_code + '\n' + marker, 1)
old_body = 'int board_late_init(void)\n{'
new_body = 'int board_late_init(void)\n{\n\tfunboy_st7701_init();\n'
content = content.replace(old_body, new_body, 1)

with open(board_c, 'w') as f:
	f.write(content)
print('OK: ST7701S init added to board.c')
PYEOF
