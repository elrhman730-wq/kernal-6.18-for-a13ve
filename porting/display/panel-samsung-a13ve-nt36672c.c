// SPDX-License-Identifier: GPL-2.0
/*
 * Samsung Galaxy A13 VE CSOT panel, Novatek NT36672C.
 *
 * Ported from the A13VE vendor 4.19.325 command table to the Linux 6.18
 * DRM/MIPI-DSI panel API.  The KTZ8864 register sequence and board power
 * order are retained from the same A13VE source.
 *
 * Copyright (C) Samsung Electronics Co., Ltd.
 */

#include <linux/backlight.h>
#include <linux/delay.h>
#include <linux/i2c.h>
#include <linux/module.h>
#include <linux/of.h>
#include <linux/gpio/consumer.h>
#include <linux/regulator/consumer.h>

#include <drm/drm_mipi_dsi.h>
#include <drm/drm_modes.h>
#include <drm/drm_panel.h>
#include <video/mipi_display.h>

#include "panel-samsung-a13ve-nt36672c-param.h"

static void a13ve_nt36672c_panel_remove(void *data);

struct a13ve_nt36672c {
	struct drm_panel panel;
	struct mipi_dsi_device *dsi;
	struct regulator *vddi;
	struct regulator *vsp;
	struct regulator *vsn;
	struct gpio_desc *reset_gpio;
	struct backlight_device *backlight;
	bool prepared;
};

static inline struct a13ve_nt36672c *to_a13ve_nt36672c(struct drm_panel *panel)
{
	return container_of(panel, struct a13ve_nt36672c, panel);
}

static int a13ve_nt36672c_write_seq(struct a13ve_nt36672c *ctx,
				    const struct lcd_seq_info *seq,
				    size_t count)
{
	size_t i;
	ssize_t ret;

	for (i = 0; i < count; i++) {
		if (seq[i].cmd) {
			ret = mipi_dsi_dcs_write_buffer(ctx->dsi, seq[i].cmd,
							seq[i].len);
			if (ret < 0 || ret != seq[i].len) {
				dev_err(&ctx->dsi->dev,
					"panel command %zu (0x%02x) failed: %zd\n",
					i, seq[i].cmd[0], ret);
				return ret < 0 ? ret : -EIO;
			}
		}

		if (seq[i].sleep && seq[i].sleep < 20)
			usleep_range(seq[i].sleep * USEC_PER_MSEC,
				     (seq[i].sleep + 1) * USEC_PER_MSEC);
		else if (seq[i].sleep)
			msleep(seq[i].sleep);
	}

	return 0;
}

/*
 * The original A13VE panel node references an I2C client at 0x11.  Resolve
 * it through a DT phandle instead of creating a second client for the same
 * address.  The client is released after each transaction sequence.
 */
static int a13ve_nt36672c_bias_write(struct a13ve_nt36672c *ctx,
				     const u8 *table, size_t len)
{
	struct device_node *bias_np;
	struct i2c_client *client;
	size_t i;
	int ret = 0;

	bias_np = of_parse_phandle(ctx->dsi->dev.of_node, "bias-controller", 0);
	if (!bias_np)
		return dev_err_probe(&ctx->dsi->dev, -EINVAL,
				     "missing bias-controller phandle\n");

	client = of_find_i2c_device_by_node(bias_np);
	of_node_put(bias_np);
	if (!client)
		return -EPROBE_DEFER;

	if (len % 3) {
		ret = -EINVAL;
		goto out;
	}

	for (i = 0; i < len; i += 3) {
		if (table[i] == TYPE_DELAY) {
			usleep_range(table[i + 1] * USEC_PER_MSEC,
				     (table[i + 1] + 1) * USEC_PER_MSEC);
			continue;
		}

		ret = i2c_smbus_write_byte_data(client, table[i + 1],
						table[i + 2]);
		if (ret < 0) {
			dev_err(&ctx->dsi->dev,
				"KTZ8864 write reg 0x%02x failed: %d\n",
				table[i + 1], ret);
			break;
		}
	}

out:
	put_device(&client->dev);
	return ret;
}

static int a13ve_nt36672c_power_on(struct a13ve_nt36672c *ctx)
{
	int ret;

	ret = regulator_enable(ctx->vddi);
	if (ret)
		return ret;

	usleep_range(2000, 2500);

	ret = a13ve_nt36672c_bias_write(ctx, KTZ8864_INIT,
					ARRAY_SIZE(KTZ8864_INIT));
	if (ret)
		goto disable_vddi;

	ret = regulator_enable(ctx->vsp);
	if (ret)
		goto bias_exit;

	usleep_range(1000, 1500);

	ret = regulator_enable(ctx->vsn);
	if (ret)
		goto disable_vsp;

	usleep_range(10000, 11000);

	/* Vendor regulator sequence drives the active-high reset: 1, 0, 1. */
	gpiod_set_value_cansleep(ctx->reset_gpio, 1);
	usleep_range(1000, 1500);
	gpiod_set_value_cansleep(ctx->reset_gpio, 0);
	usleep_range(3000, 3500);
	gpiod_set_value_cansleep(ctx->reset_gpio, 1);
	usleep_range(10000, 11000);

	return 0;

disable_vsp:
	regulator_disable(ctx->vsp);
bias_exit:
	a13ve_nt36672c_bias_write(ctx, KTZ8864_EXIT,
				  ARRAY_SIZE(KTZ8864_EXIT));
disable_vddi:
	regulator_disable(ctx->vddi);
	return ret;
}

static void a13ve_nt36672c_power_off(struct a13ve_nt36672c *ctx)
{
	msleep(70);
	gpiod_set_value_cansleep(ctx->reset_gpio, 0);

	regulator_disable(ctx->vsn);
	usleep_range(1000, 1500);
	regulator_disable(ctx->vsp);
	usleep_range(1000, 1500);

	a13ve_nt36672c_bias_write(ctx, KTZ8864_EXIT,
				  ARRAY_SIZE(KTZ8864_EXIT));
	regulator_disable(ctx->vddi);
	msleep(35);
}

static int a13ve_nt36672c_backlight_update(struct backlight_device *bd)
{
	struct a13ve_nt36672c *ctx = bl_get_data(bd);
	u8 value;
	int ret;

	if (!ctx->prepared)
		return 0;

	if (bd->props.power != FB_BLANK_UNBLANK ||
	    bd->props.state & BL_CORE_FBBLANK)
		value = 0;
	else
		value = brightness_table[bd->props.brightness];

	ret = mipi_dsi_dcs_write(ctx->dsi, LDI_REG_BRIGHTNESS, &value, 1);
	if (ret < 0)
		dev_err(&ctx->dsi->dev, "brightness write failed: %d\n", ret);

	return ret < 0 ? ret : 0;
}

static const struct backlight_ops a13ve_nt36672c_backlight_ops = {
	.update_status = a13ve_nt36672c_backlight_update,
};

static int a13ve_nt36672c_prepare(struct drm_panel *panel)
{
	struct a13ve_nt36672c *ctx = to_a13ve_nt36672c(panel);
	int ret;

	if (ctx->prepared)
		return 0;

	ret = a13ve_nt36672c_power_on(ctx);
	if (ret)
		return dev_err_probe(&ctx->dsi->dev, ret,
				     "panel power-on sequence failed\n");

	ret = a13ve_nt36672c_write_seq(ctx, LCD_SEQ_INIT_1,
				       ARRAY_SIZE(LCD_SEQ_INIT_1));
	if (ret)
		goto power_off;

	ctx->prepared = true;
	return 0;

power_off:
	a13ve_nt36672c_power_off(ctx);
	return ret;
}

static int a13ve_nt36672c_enable(struct drm_panel *panel)
{
	struct a13ve_nt36672c *ctx = to_a13ve_nt36672c(panel);

	return backlight_enable(ctx->backlight);
}

static int a13ve_nt36672c_disable(struct drm_panel *panel)
{
	struct a13ve_nt36672c *ctx = to_a13ve_nt36672c(panel);

	return backlight_disable(ctx->backlight);
}

static int a13ve_nt36672c_unprepare(struct drm_panel *panel)
{
	struct a13ve_nt36672c *ctx = to_a13ve_nt36672c(panel);
	int ret;

	if (!ctx->prepared)
		return 0;

	backlight_disable(ctx->backlight);
	ret = a13ve_nt36672c_write_seq(ctx, LCD_SEQ_EXIT_1,
				       ARRAY_SIZE(LCD_SEQ_EXIT_1));
	ctx->prepared = false;
	a13ve_nt36672c_power_off(ctx);

	return ret;
}

static const struct drm_display_mode a13ve_nt36672c_mode = {
	.clock = 175835,
	.hdisplay = 1080,
	.hsync_start = 1178,
	.hsync_end = 1188,
	.htotal = 1206,
	.vdisplay = 2408,
	.vsync_start = 2418,
	.vsync_end = 2420,
	.vtotal = 2430,
	.type = DRM_MODE_TYPE_DRIVER | DRM_MODE_TYPE_PREFERRED,
};

static int a13ve_nt36672c_get_modes(struct drm_panel *panel,
				    struct drm_connector *connector)
{
	struct drm_display_mode *mode;

	mode = drm_mode_duplicate(connector->dev, &a13ve_nt36672c_mode);
	if (!mode)
		return -ENOMEM;

	connector->display_info.width_mm = 68;
	connector->display_info.height_mm = 153;
	drm_mode_set_name(mode);
	drm_mode_probed_add(connector, mode);

	return 1;
}

static const struct drm_panel_funcs a13ve_nt36672c_panel_funcs = {
	.prepare = a13ve_nt36672c_prepare,
	.enable = a13ve_nt36672c_enable,
	.disable = a13ve_nt36672c_disable,
	.unprepare = a13ve_nt36672c_unprepare,
	.get_modes = a13ve_nt36672c_get_modes,
};

static int a13ve_nt36672c_probe(struct mipi_dsi_device *dsi)
{
	struct device *dev = &dsi->dev;
	struct a13ve_nt36672c *ctx;
	struct backlight_properties props = {
		.type = BACKLIGHT_RAW,
		.max_brightness = EXTEND_BRIGHTNESS,
		.brightness = UI_DEFAULT_BRIGHTNESS,
	};
	int ret;

	ctx = devm_drm_panel_alloc(dev, struct a13ve_nt36672c, panel,
				   &a13ve_nt36672c_panel_funcs,
				   DRM_MODE_CONNECTOR_DSI);
	if (IS_ERR(ctx))
		return PTR_ERR(ctx);

	ctx->dsi = dsi;
	ctx->vddi = devm_regulator_get(dev, "vddi");
	if (IS_ERR(ctx->vddi))
		return dev_err_probe(dev, PTR_ERR(ctx->vddi),
				     "failed to get vddi supply\n");

	ctx->vsp = devm_regulator_get(dev, "vsp");
	if (IS_ERR(ctx->vsp))
		return dev_err_probe(dev, PTR_ERR(ctx->vsp),
				     "failed to get vsp supply\n");

	ctx->vsn = devm_regulator_get(dev, "vsn");
	if (IS_ERR(ctx->vsn))
		return dev_err_probe(dev, PTR_ERR(ctx->vsn),
				     "failed to get vsn supply\n");

	ctx->reset_gpio = devm_gpiod_get(dev, "reset", GPIOD_OUT_LOW);
	if (IS_ERR(ctx->reset_gpio))
		return dev_err_probe(dev, PTR_ERR(ctx->reset_gpio),
				     "failed to get reset GPIO\n");

	ctx->backlight = devm_backlight_device_register(dev,
				"a13ve-panel-backlight", dev, ctx,
				&a13ve_nt36672c_backlight_ops, &props);
	if (IS_ERR(ctx->backlight))
		return dev_err_probe(dev, PTR_ERR(ctx->backlight),
				     "failed to register backlight\n");

	mipi_dsi_set_drvdata(dsi, ctx);

	dsi->lanes = 4;
	dsi->format = MIPI_DSI_FMT_RGB888;
	dsi->mode_flags = MIPI_DSI_MODE_VIDEO | MIPI_DSI_MODE_VIDEO_BURST |
			  MIPI_DSI_MODE_VIDEO_HSE | MIPI_DSI_MODE_LPM;

	/*
	 * Linux 6.18 devm_drm_panel_alloc() allocates and initializes the
	 * panel, but does not register it. Registration is still drm_panel_add().
	 * Tie removal to the device lifetime explicitly.
	 */
	drm_panel_add(&ctx->panel);
	ret = devm_add_action_or_reset(dev, a13ve_nt36672c_panel_remove,
				       &ctx->panel);
	if (ret)
		return ret;

	ret = devm_mipi_dsi_attach(dev, dsi);
	if (ret)
		return dev_err_probe(dev, ret, "failed to attach DSI panel\n");

	return 0;
}

static void a13ve_nt36672c_panel_remove(void *data)
{
	drm_panel_remove(data);
}

static const struct of_device_id a13ve_nt36672c_of_match[] = {
	{ .compatible = "samsung,a13ve-nt36672c-csot" },
	{ }
};
MODULE_DEVICE_TABLE(of, a13ve_nt36672c_of_match);

static struct mipi_dsi_driver a13ve_nt36672c_driver = {
	.probe = a13ve_nt36672c_probe,
	.driver = {
		.name = "panel-samsung-a13ve-nt36672c",
		.of_match_table = a13ve_nt36672c_of_match,
	},
};
module_mipi_dsi_driver(a13ve_nt36672c_driver);

MODULE_DESCRIPTION("Samsung Galaxy A13 VE CSOT NT36672C MIPI-DSI panel");
MODULE_AUTHOR("OpenAI");
MODULE_LICENSE("GPL");
