// SPDX-License-Identifier: GPL-2.0-only
/*
 * DDR QoS voting through the AOP, for SoCs whose ACV has no perf mode bit.
 */

#define pr_fmt(fmt) "qcom-dcvs-qmp: " fmt

#include <linux/device.h>
#include <linux/err.h>
#include <linux/soc/qcom/qcom_aoss.h>
#include <soc/qcom/dcvs.h>
#include "dcvs_private.h"

static int send_ddr_perfmode(struct dcvs_path *path, bool on)
{
	return qmp_send(path->data, "{class: ddr, perfmode: %s}",
			on ? "on" : "off");
}

static int commit_qmp_freq(struct dcvs_path *path, struct dcvs_freq *freqs,
							u32 update_mask)
{
	int ret;

	ret = send_ddr_perfmode(path, freqs->ib);
	if (ret < 0) {
		dev_err_ratelimited(path->dev, "ddr perfmode request failed: %d\n",
				    ret);
		return ret;
	}
	path->cur_freq.ib = freqs->ib;
	path->cur_freq.ab = freqs->ab;

	return ret;
}

/* The AOP keeps the last request, so do not leave it on in suspend */
int qmp_sp_suspend(struct dcvs_path *path)
{
	int ret = 0;

	mutex_lock(&path->voter_lock);
	if (path->cur_freq.ib)
		ret = send_ddr_perfmode(path, false);
	mutex_unlock(&path->voter_lock);
	if (ret < 0)
		dev_err(path->dev, "ddr perfmode off failed: %d\n", ret);

	return 0;
}

int qmp_sp_resume(struct dcvs_path *path)
{
	int ret = 0;

	mutex_lock(&path->voter_lock);
	if (path->cur_freq.ib)
		ret = send_ddr_perfmode(path, true);
	mutex_unlock(&path->voter_lock);
	if (ret < 0)
		dev_err(path->dev, "ddr perfmode on failed: %d\n", ret);

	return 0;
}

static void put_qmp(void *data)
{
	qmp_put(data);
}

int setup_qmp_sp_device(struct device *dev, struct dcvs_hw *hw,
					struct dcvs_path *path)
{
	struct qmp *qmp;
	int ret;

	if (hw->type != DCVS_DDRQOS)
		return -EINVAL;

	qmp = qmp_get(dev);
	if (IS_ERR(qmp))
		return dev_err_probe(dev, PTR_ERR(qmp), "Unable to get qmp\n");

	ret = devm_add_action_or_reset(dev, put_qmp, qmp);
	if (ret)
		return ret;

	path->data = qmp;
	path->commit_dcvs_freqs = commit_qmp_freq;
	dev_set_drvdata(dev, path);

	return 0;
}
