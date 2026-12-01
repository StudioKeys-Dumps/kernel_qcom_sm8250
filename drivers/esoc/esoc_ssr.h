/* SPDX-License-Identifier: GPL-2.0-only */
#ifndef __ESOC_SSR_H__
#define __ESOC_SSR_H__

#include <linux/device.h>
#include <linux/errno.h>
#include <linux/types.h>

struct subsys_device;

struct subsys_desc {
	const char *name;
	struct device *dev;
	int (*shutdown)(const struct subsys_desc *desc, bool force_stop);
	int (*powerup)(const struct subsys_desc *desc);
	int (*ramdump)(int want_dumps, const struct subsys_desc *desc);
	int sysmon_shutdown_ret;
};

struct subsys_device *subsys_register(struct subsys_desc *desc);
void subsys_unregister(struct subsys_device *subsys);
int subsystem_restart_dev(struct subsys_device *subsys);
void subsys_set_crash_status(struct subsys_device *subsys, bool crashed);

int msm_subsys_init(void);
void msm_subsys_exit(void);

static inline int sysmon_send_shutdown(struct subsys_desc *desc)
{
	return -EOPNOTSUPP;
}

static inline int sysmon_get_reason(struct subsys_desc *desc, char *buf,
				    size_t len)
{
	if (len)
		buf[0] = '\0';
	return 0;
}

static inline void subsys_save_reason(const char *name, char *reason)
{
}

#endif
