// SPDX-License-Identifier: GPL-2.0-only
/*
 * Copyright (c) 2014-2015, 2017-2019, The Linux Foundation. All rights reserved.
 */

#include <linux/of_platform.h>
#include <linux/regmap.h>
#include "esoc-mdm.h"

#define PMX55_SPMI_USID			8
#define PMX55_PON_BASE			0x800
#define PON_SW_RST_S2_CTL		0x62
#define PON_SW_RST_S2_CTL2		0x63
#define PON_SW_RST_GO			0x64
#define PON_SW_RST_GO_VAL		0xa5
#define PON_RESET_EN			BIT(7)
#define PON_POWER_OFF_WARM_RESET	0x01
#define PON_SLEEP_CLK_WAIT_US		500

static struct regmap *sdx55m_pon_regmap(struct mdm_ctrl *mdm)
{
	struct device_node *np = mdm->pon_np;
	struct device_node *parent;
	struct platform_device *pdev;
	struct regmap *regmap = NULL;
	u32 base, usid;

	if (!np) {
		dev_err(mdm->dev, "no qcom,mdm-pon node, skipping reset\n");
		return NULL;
	}

	parent = of_get_parent(np);
	if (of_property_read_u32_index(np, "reg", 0, &base) ||
	    base != PMX55_PON_BASE ||
	    of_property_read_u32_index(parent, "reg", 0, &usid) ||
	    usid != PMX55_SPMI_USID) {
		dev_err(mdm->dev, "%pOF is not the PMX55 PON, skipping reset\n",
			np);
		goto out;
	}

	pdev = of_find_device_by_node(np);
	if (!pdev) {
		dev_err(mdm->dev, "%pOF has no device, skipping reset\n", np);
		goto out;
	}
	if (pdev->dev.parent && pdev->dev.parent->of_node == parent)
		regmap = dev_get_regmap(pdev->dev.parent, NULL);
	put_device(&pdev->dev);
	if (!regmap)
		dev_err(mdm->dev, "%pOF has no SPMI regmap, skipping reset\n",
			parent);
out:
	of_node_put(parent);
	return regmap;
}

static int sdx55m_pon_reset(struct mdm_ctrl *mdm, u8 type)
{
	struct regmap *regmap = sdx55m_pon_regmap(mdm);
	int rc;

	if (!regmap)
		return -ENODEV;

	rc = regmap_write(regmap, PMX55_PON_BASE + PON_SW_RST_S2_CTL2, 0);
	if (rc)
		return rc;
	udelay(PON_SLEEP_CLK_WAIT_US);

	rc = regmap_write(regmap, PMX55_PON_BASE + PON_SW_RST_S2_CTL, type);
	if (rc)
		return rc;

	rc = regmap_write(regmap, PMX55_PON_BASE + PON_SW_RST_S2_CTL2,
			  PON_RESET_EN);
	if (rc)
		return rc;
	udelay(PON_SLEEP_CLK_WAIT_US);

	return regmap_write(regmap, PMX55_PON_BASE + PON_SW_RST_GO,
			    PON_SW_RST_GO_VAL);
}

static int sdx55m_toggle_soft_reset(struct mdm_ctrl *mdm, bool atomic)
{
	int rc;

	esoc_mdm_log("Doing a Warm reset using SPMI\n");
	rc = sdx55m_pon_reset(mdm, PON_POWER_OFF_WARM_RESET);
	if (rc) {
		dev_err(mdm->dev, "SPMI warm reset failed\n");
		esoc_mdm_log("SPMI warm reset failed\n");
		return rc;
	}
	esoc_mdm_log("Warm reset done using SPMI\n");
	return 0;
}

static int mdm4x_do_first_power_on(struct mdm_ctrl *mdm)
{
	int i;
	int pblrdy;
	struct device *dev = mdm->dev;

	esoc_mdm_log("Powering on modem for the first time\n");
	dev_dbg(dev, "Powering on modem for the first time\n");
	if (mdm->esoc->auto_boot)
		return 0;

	mdm_toggle_soft_reset(mdm, false);
	/* Add a delay to allow PON sequence to complete*/
	msleep(150);
	esoc_mdm_log("Setting AP2MDM_STATUS = 1\n");
	gpio_direction_output(MDM_GPIO(mdm, AP2MDM_STATUS), 1);
	if (gpio_is_valid(MDM_GPIO(mdm, MDM2AP_PBLRDY))) {
		for (i = 0; i  < MDM_PBLRDY_CNT; i++) {
			pblrdy = gpio_get_value(MDM_GPIO(mdm, MDM2AP_PBLRDY));
			if (pblrdy)
				break;
			usleep_range(5000, 6000);
		}
		dev_dbg(dev, "pblrdy i:%d\n", i);
		msleep(200);
	}
	/*
	 * No PBLRDY gpio associated with this modem
	 * Send request for image. Let userspace confirm establishment of
	 * link to external modem.
	 */
	else {
		esoc_mdm_log("Queueing the request: ESOC_REQ_IMG\n");
		esoc_clink_queue_request(ESOC_REQ_IMG, mdm->esoc);
	}
	return 0;
}

static int sdx55m_power_down(struct mdm_ctrl *mdm)
{
	esoc_mdm_log("Performing warm reset as cold reset is not supported\n");
	return sdx55m_toggle_soft_reset(mdm, false);
}

static int sdx55m_pon_dt_init(struct mdm_ctrl *mdm)
{
	mdm->pon_np = of_parse_phandle(mdm->dev->of_node, "qcom,mdm-pon", 0);
	if (!mdm->pon_np)
		dev_err(mdm->dev, "qcom,mdm-pon missing, modem reset disabled\n");
	return 0;
}

struct mdm_pon_ops sdx55m_pon_ops = {
	.pon = mdm4x_do_first_power_on,
	.soft_reset = sdx55m_toggle_soft_reset,
	.poff_force = sdx55m_power_down,
	.dt_init = sdx55m_pon_dt_init,
};
