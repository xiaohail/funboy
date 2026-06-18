#!/usr/bin/env python3
"""Add funboy panel support to ST7701 driver."""
import sys

ST7701 = sys.argv[1]
with open(ST7701, 'r') as f:
    content = f.read()

FUNBOY_MODE = '''static const struct drm_display_mode funboy_mode = {
\t.clock\t\t= 26800,
\t.hdisplay\t= 480,
\t.hsync_start\t= 480 + 10,
\t.hsync_end\t= 480 + 10 + 10,
\t.htotal\t\t= 480 + 10 + 10 + 20,
\t.vdisplay\t= 800,
\t.vsync_start\t= 800 + 10,
\t.vsync_end\t= 800 + 10 + 10,
\t.vtotal\t\t= 800 + 10 + 10 + 20,
\t.width_mm\t= 56,
\t.height_mm\t= 93,
\t.type = DRM_MODE_TYPE_DRIVER | DRM_MODE_TYPE_PREFERRED,
};

'''

FUNBOY_GIP = '''static void funboy_gip_sequence(struct st7701 *st7701)
{
\tst7701_switch_cmd_bkx(st7701, true, 3);
\tST7701_WRITE(st7701, 0xEF, 0x08);
\tst7701_switch_cmd_bkx(st7701, true, 0);
\tST7701_WRITE(st7701, 0xC3, 0x02, 0x02, 0x00);
\tST7701_WRITE(st7701, 0xCD, 0x08);
\tST7701_WRITE(st7701, 0xE0, 0x00, 0x1B, 0x02);
\tST7701_WRITE(st7701, 0xE1, 0x08, 0xA0, 0x00, 0x00, 0x07, 0xA0,
\t\t   0x00, 0x00, 0x00, 0x44, 0x44);
\tST7701_WRITE(st7701, 0xE2, 0x11, 0x11, 0x44, 0x44, 0xED, 0xA0,
\t\t   0x00, 0x00, 0xEC, 0xA0, 0x00, 0x00);
\tST7701_WRITE(st7701, 0xE3, 0x00, 0x00, 0x11, 0x11);
\tST7701_WRITE(st7701, 0xE4, 0x44, 0x44);
\tST7701_WRITE(st7701, 0xE5, 0x0A, 0xE9, 0xD8, 0xA0, 0x0C, 0xEB,
\t\t   0xD8, 0xA0, 0x0E, 0xED, 0xD8, 0xA0, 0x10, 0xEF,
\t\t   0xD8, 0xA0);
\tST7701_WRITE(st7701, 0xE6, 0x00, 0x00, 0x11, 0x11);
\tST7701_WRITE(st7701, 0xE7, 0x44, 0x44);
\tST7701_WRITE(st7701, 0xE8, 0x09, 0xE8, 0xD8, 0xA0, 0x0B, 0xEA,
\t\t   0xD8, 0xA0, 0x0D, 0xEC, 0xD8, 0xA0, 0x0F, 0xEE,
\t\t   0xD8, 0xA0);
\tST7701_WRITE(st7701, 0xEB, 0x02, 0x00, 0xE4, 0xE4, 0x88,
\t\t   0x00, 0x40);
\tST7701_WRITE(st7701, 0xEC, 0x3C, 0x00);
\tST7701_WRITE(st7701, 0xED, 0xAB, 0x89, 0x76, 0x54, 0x02,
\t\t   0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0x20, 0x45,
\t\t   0x67, 0x98, 0xBA);
\tST7701_WRITE(st7701, 0xEF, 0x10, 0x0D, 0x04, 0x08, 0x3F, 0x1F);
\tst7701_switch_cmd_bkx(st7701, false, 0);
\tST7701_WRITE(st7701, 0x3A, 0x77);
\tst7701_switch_cmd_bkx(st7701, true, 0);
\tST7701_WRITE(st7701, 0xE8, 0x00, 0x0E);
\tst7701_switch_cmd_bkx(st7701, false, 0);
\tST7701_WRITE(st7701, 0xE8, 0x00, 0x0C);
\tmsleep(10);
\tST7701_WRITE(st7701, 0xE8, 0x00, 0x00);
\tST7701_WRITE(st7701, 0x35, 0x00);
\tST7701_WRITE(st7701, 0x36, 0x08);
\tST7701_WRITE(st7701, 0x21, 0x00);
}

'''

FUNBOY_DESC = '''static const struct st7701_panel_desc funboy_desc = {
\t.mode = &funboy_mode,
\t.lanes = 0,
\t.format = MIPI_DSI_FMT_RGB888,
\t.panel_sleep_delay = 80,
\t.gip_sequence = funboy_gip_sequence,
\t.pv_gamma = {
\t\tCFIELD_PREP(ST7701_CMD2_BK0_GAMCTRL_AJ_MASK, 0) |
\t\tCFIELD_PREP(ST7701_CMD2_BK0_GAMCTRL_VC0_MASK, 0),
\t\tCFIELD_PREP(ST7701_CMD2_BK0_GAMCTRL_AJ_MASK, 0) |
\t\tCFIELD_PREP(ST7701_CMD2_BK0_GAMCTRL_VC4_MASK, 0x11),
\t\tCFIELD_PREP(ST7701_CMD2_BK0_GAMCTRL_AJ_MASK, 0) |
\t\tCFIELD_PREP(ST7701_CMD2_BK0_GAMCTRL_VC8_MASK, 0x18),
\t\tCFIELD_PREP(ST7701_CMD2_BK0_GAMCTRL_AJ_MASK, 0) |
\t\tCFIELD_PREP(ST7701_CMD2_BK0_GAMCTRL_VC16_MASK, 0x0E),
\t\tCFIELD_PREP(ST7701_CMD2_BK0_GAMCTRL_AJ_MASK, 0) |
\t\tCFIELD_PREP(ST7701_CMD2_BK0_GAMCTRL_VC24_MASK, 0x11),
\t\tCFIELD_PREP(ST7701_CMD2_BK0_GAMCTRL_AJ_MASK, 0) |
\t\tCFIELD_PREP(ST7701_CMD2_BK0_GAMCTRL_VC52_MASK, 0x06),
\t\tCFIELD_PREP(ST7701_CMD2_BK0_GAMCTRL_AJ_MASK, 0) |
\t\tCFIELD_PREP(ST7701_CMD2_BK0_GAMCTRL_VC80_MASK, 0x07),
\t\tCFIELD_PREP(ST7701_CMD2_BK0_GAMCTRL_AJ_MASK, 0) |
\t\tCFIELD_PREP(ST7701_CMD2_BK0_GAMCTRL_VC108_MASK, 0x08),
\t\tCFIELD_PREP(ST7701_CMD2_BK0_GAMCTRL_AJ_MASK, 0) |
\t\tCFIELD_PREP(ST7701_CMD2_BK0_GAMCTRL_VC147_MASK, 0x07),
\t\tCFIELD_PREP(ST7701_CMD2_BK0_GAMCTRL_AJ_MASK, 0) |
\t\tCFIELD_PREP(ST7701_CMD2_BK0_GAMCTRL_VC175_MASK, 0x22),
\t\tCFIELD_PREP(ST7701_CMD2_BK0_GAMCTRL_AJ_MASK, 0) |
\t\tCFIELD_PREP(ST7701_CMD2_BK0_GAMCTRL_VC203_MASK, 0x04),
\t\tCFIELD_PREP(ST7701_CMD2_BK0_GAMCTRL_AJ_MASK, 0) |
\t\tCFIELD_PREP(ST7701_CMD2_BK0_GAMCTRL_VC231_MASK, 0x12),
\t\tCFIELD_PREP(ST7701_CMD2_BK0_GAMCTRL_AJ_MASK, 0) |
\t\tCFIELD_PREP(ST7701_CMD2_BK0_GAMCTRL_VC239_MASK, 0x0F),
\t\tCFIELD_PREP(ST7701_CMD2_BK0_GAMCTRL_AJ_MASK, 0) |
\t\tCFIELD_PREP(ST7701_CMD2_BK0_GAMCTRL_VC247_MASK, 0xAA),
\t\tCFIELD_PREP(ST7701_CMD2_BK0_GAMCTRL_AJ_MASK, 0) |
\t\tCFIELD_PREP(ST7701_CMD2_BK0_GAMCTRL_VC251_MASK, 0x31),
\t\tCFIELD_PREP(ST7701_CMD2_BK0_GAMCTRL_AJ_MASK, 0) |
\t\tCFIELD_PREP(ST7701_CMD2_BK0_GAMCTRL_VC255_MASK, 0x18),
\t},
\t.nv_gamma = {
\t\tCFIELD_PREP(ST7701_CMD2_BK0_GAMCTRL_AJ_MASK, 0) |
\t\tCFIELD_PREP(ST7701_CMD2_BK0_GAMCTRL_VC0_MASK, 0),
\t\tCFIELD_PREP(ST7701_CMD2_BK0_GAMCTRL_AJ_MASK, 0) |
\t\tCFIELD_PREP(ST7701_CMD2_BK0_GAMCTRL_VC4_MASK, 0x11),
\t\tCFIELD_PREP(ST7701_CMD2_BK0_GAMCTRL_AJ_MASK, 0) |
\t\tCFIELD_PREP(ST7701_CMD2_BK0_GAMCTRL_VC8_MASK, 0x19),
\t\tCFIELD_PREP(ST7701_CMD2_BK0_GAMCTRL_AJ_MASK, 0) |
\t\tCFIELD_PREP(ST7701_CMD2_BK0_GAMCTRL_VC16_MASK, 0x0E),
\t\tCFIELD_PREP(ST7701_CMD2_BK0_GAMCTRL_AJ_MASK, 0) |
\t\tCFIELD_PREP(ST7701_CMD2_BK0_GAMCTRL_VC24_MASK, 0x12),
\t\tCFIELD_PREP(ST7701_CMD2_BK0_GAMCTRL_AJ_MASK, 0) |
\t\tCFIELD_PREP(ST7701_CMD2_BK0_GAMCTRL_VC52_MASK, 0x07),
\t\tCFIELD_PREP(ST7701_CMD2_BK0_GAMCTRL_AJ_MASK, 0) |
\t\tCFIELD_PREP(ST7701_CMD2_BK0_GAMCTRL_VC80_MASK, 0x08),
\t\tCFIELD_PREP(ST7701_CMD2_BK0_GAMCTRL_AJ_MASK, 0) |
\t\tCFIELD_PREP(ST7701_CMD2_BK0_GAMCTRL_VC108_MASK, 0x08),
\t\tCFIELD_PREP(ST7701_CMD2_BK0_GAMCTRL_AJ_MASK, 0) |
\t\tCFIELD_PREP(ST7701_CMD2_BK0_GAMCTRL_VC147_MASK, 0x08),
\t\tCFIELD_PREP(ST7701_CMD2_BK0_GAMCTRL_AJ_MASK, 0) |
\t\tCFIELD_PREP(ST7701_CMD2_BK0_GAMCTRL_VC175_MASK, 0x22),
\t\tCFIELD_PREP(ST7701_CMD2_BK0_GAMCTRL_AJ_MASK, 0) |
\t\tCFIELD_PREP(ST7701_CMD2_BK0_GAMCTRL_VC203_MASK, 0x04),
\t\tCFIELD_PREP(ST7701_CMD2_BK0_GAMCTRL_AJ_MASK, 0) |
\t\tCFIELD_PREP(ST7701_CMD2_BK0_GAMCTRL_VC231_MASK, 0x11),
\t\tCFIELD_PREP(ST7701_CMD2_BK0_GAMCTRL_AJ_MASK, 0) |
\t\tCFIELD_PREP(ST7701_CMD2_BK0_GAMCTRL_VC239_MASK, 0x11),
\t\tCFIELD_PREP(ST7701_CMD2_BK0_GAMCTRL_AJ_MASK, 0) |
\t\tCFIELD_PREP(ST7701_CMD2_BK0_GAMCTRL_VC247_MASK, 0xA9),
\t\tCFIELD_PREP(ST7701_CMD2_BK0_GAMCTRL_AJ_MASK, 0) |
\t\tCFIELD_PREP(ST7701_CMD2_BK0_GAMCTRL_VC251_MASK, 0x32),
\t\tCFIELD_PREP(ST7701_CMD2_BK0_GAMCTRL_AJ_MASK, 0) |
\t\tCFIELD_PREP(ST7701_CMD2_BK0_GAMCTRL_VC255_MASK, 0x18),
\t},
\t.nlinv = 1,
\t.vop_uv = 4737500,
\t.vcom_uv = 700000,
\t.vgh_mv = 15000,
\t.vgl_mv = -10482,
\t.avdd_mv = 6400,
\t.avcl_mv = -4600,
\t.gamma_op_bias = OP_BIAS_MIDDLE,
\t.input_op_bias = OP_BIAS_OFF,
\t.output_op_bias = OP_BIAS_MIN,
\t.t2d_ns = 1600,
\t.t3d_ns = 10400,
\t.eot_en = false,
};

'''

# 8-bit SPI write with 0x02/0x00 prefix for ST7701S 3-wire mode
# Matching U-Boot's st7701_cmd() protocol
SPI_WRITE = '''/* ST7701S 3-wire SPI: 8-bit with 0x02/0x00 write prefix.
 * Matches U-Boot st7701_cmd() protocol. */
static int st7701_spi_write(struct st7701 *st7701, u8 cmd, const u8 *seq,
\t\t\t     size_t len)
{
\tstruct spi_device *spi = to_spi_device(st7701->panel.dev);
\tu8 *buf;
\tint ret;

\tbuf = kzalloc(3 + len, GFP_KERNEL);
\tif (!buf)
\t\treturn -ENOMEM;

\tbuf[0] = 0x02;  /* Write prefix */
\tbuf[1] = 0x00;  /* Register space */
\tbuf[2] = cmd;   /* Command byte */
\tif (len)
\t\tmemcpy(buf + 3, seq, len);

\tret = spi_write(spi, buf, 3 + len);
\tkfree(buf);
\treturn ret;
}

'''

# 1. Insert simple SPI write function before st7701_spi_probe
probe_marker = 'static int st7701_spi_probe(struct spi_device *spi)\n{'
assert probe_marker in content, f"st7701_spi_probe not found"
content = content.replace(probe_marker, SPI_WRITE + probe_marker)

# 2. Insert funboy_mode + funboy_gip + funboy_desc before rg_arc_desc
desc_marker = 'static const struct st7701_panel_desc rg_arc_desc = {'
assert desc_marker in content, f"rg_arc_desc not found"
content = content.replace(desc_marker, FUNBOY_MODE + FUNBOY_GIP + FUNBOY_DESC + desc_marker)

# 3. Add of_device_id entry (only in st7701_spi_of_match, not dsi)
# Use a more specific match to avoid replacing in DSI table
spi_of_match_old = '''static const struct of_device_id st7701_spi_of_match[] = {
\t{ .compatible = "anbernic,rg28xx-panel", .data = &rg28xx_desc },'''
spi_of_match_new = '''static const struct of_device_id st7701_spi_of_match[] = {
\t{ .compatible = "funboy,st7701-480x800", .data = &funboy_desc },
\t{ .compatible = "anbernic,rg28xx-panel", .data = &rg28xx_desc },'''
content = content.replace(spi_of_match_old, spi_of_match_new, 1)

# 4. Add spi_device_id entry
content = content.replace(
    '\t{ "rg28xx-panel" },',
    '\t{ "funboy,st7701-480x800" },\n\t{ "rg28xx-panel" },',
    1
)

# 5. Modify st7701_spi_probe to skip DBI for RGB panels
# Replace the probe to handle panels without D/CX GPIO
old_probe_body = '''\tst7701 = dev_get_drvdata(&spi->dev);
\tst7701->write_command = st7701_dbi_write;

\tdc = devm_gpiod_get_optional(&spi->dev, "dc", GPIOD_OUT_LOW);
\tif (IS_ERR(dc))
\t\treturn dev_err_probe(&spi->dev, PTR_ERR(dc), "Failed to get GPIO for D/CX\\n");

\terr = mipi_dbi_spi_init(spi, &st7701->dbi, dc);
\tif (err)
\t\treturn dev_err_probe(&spi->dev, err, "Failed to init MIPI DBI\\n");
\tst7701->dbi.read_commands = NULL;

\treturn 0;'''

new_probe_body = '''\tst7701 = dev_get_drvdata(&spi->dev);

\tdc = devm_gpiod_get_optional(&spi->dev, "dc", GPIOD_OUT_LOW);
\tif (IS_ERR(dc))
\t\treturn dev_err_probe(&spi->dev, PTR_ERR(dc), "Failed to get GPIO for D/CX\\n");

\t/* RGB panel with SPI init: skip DBI, use 9-bit SPI writes */
\tif (!dc) {
\t\tst7701->write_command = st7701_spi_write;
\t\treturn 0;
\t}

\tst7701->write_command = st7701_dbi_write;
\terr = mipi_dbi_spi_init(spi, &st7701->dbi, dc);
\tif (err)
\t\treturn dev_err_probe(&spi->dev, err, "Failed to init MIPI DBI\\n");
\tst7701->dbi.read_commands = NULL;

\treturn 0;'''

content = content.replace(old_probe_body, new_probe_body, 1)

with open(ST7701, 'w') as f:
    f.write(content)
print(f"OK: funboy panel + 9-bit SPI patched in {ST7701}")
