// SPDX-License-Identifier: GPL-2.0-only

#include <linux/atomic.h>
#include <linux/cdev.h>
#include <linux/device.h>
#include <linux/fs.h>
#include <linux/idr.h>
#include <linux/kernel.h>
#include <linux/module.h>
#include <linux/mutex.h>
#include <linux/panic.h>
#include <linux/slab.h>
#include <linux/sysfs.h>
#include <linux/workqueue.h>
#include "esoc_ssr.h"

#define SUBSYS_MAX	4

enum subsys_state {
	SUBSYS_OFFLINE,
	SUBSYS_ONLINE,
};

enum subsys_restart_level {
	RESTART_SYSTEM,
	RESTART_RELATED,
};

static const char * const subsys_states[] = {
	[SUBSYS_OFFLINE] = "OFFLINE",
	[SUBSYS_ONLINE] = "ONLINE",
};

static const char * const restart_levels[] = {
	[RESTART_SYSTEM] = "SYSTEM",
	[RESTART_RELATED] = "RELATED",
};

struct subsys_device {
	struct device dev;
	struct subsys_desc *desc;
	struct cdev *cdev;
	struct device *char_dev;
	struct mutex lock;
	struct work_struct restart_work;
	int id;
	int count;
	enum subsys_state state;
	enum subsys_restart_level restart_level;
	atomic_t crash_count;
	bool crashed;
};

#define to_subsys(d) container_of(d, struct subsys_device, dev)

static DEFINE_IDA(subsys_ida);
static DEFINE_MUTEX(subsys_table_lock);
static struct subsys_device *subsys_table[SUBSYS_MAX];
static dev_t subsys_devt;
static struct class *subsys_class;

static ssize_t name_show(struct device *dev, struct device_attribute *attr,
			 char *buf)
{
	return sysfs_emit(buf, "%s\n", to_subsys(dev)->desc->name);
}
static DEVICE_ATTR_RO(name);

static ssize_t state_show(struct device *dev, struct device_attribute *attr,
			  char *buf)
{
	return sysfs_emit(buf, "%s\n",
			  subsys_states[READ_ONCE(to_subsys(dev)->state)]);
}
static DEVICE_ATTR_RO(state);

static ssize_t restart_level_show(struct device *dev,
				  struct device_attribute *attr, char *buf)
{
	struct subsys_device *subsys = to_subsys(dev);

	return sysfs_emit(buf, "%s\n",
			  restart_levels[READ_ONCE(subsys->restart_level)]);
}

static ssize_t restart_level_store(struct device *dev,
				   struct device_attribute *attr,
				   const char *buf, size_t count)
{
	int level = sysfs_match_string(restart_levels, buf);

	if (level < 0)
		return level;

	WRITE_ONCE(to_subsys(dev)->restart_level, level);
	return count;
}
static DEVICE_ATTR_RW(restart_level);

static ssize_t crash_count_show(struct device *dev,
				struct device_attribute *attr, char *buf)
{
	return sysfs_emit(buf, "%d\n",
			  atomic_read(&to_subsys(dev)->crash_count));
}
static DEVICE_ATTR_RO(crash_count);

static struct attribute *subsys_attrs[] = {
	&dev_attr_name.attr,
	&dev_attr_state.attr,
	&dev_attr_restart_level.attr,
	&dev_attr_crash_count.attr,
	NULL,
};
ATTRIBUTE_GROUPS(subsys);

static const struct bus_type subsys_bus_type = {
	.name = "msm_subsys",
	.dev_groups = subsys_groups,
};

static int subsys_get(struct subsys_device *subsys)
{
	int ret = 0;

	mutex_lock(&subsys->lock);
	if (!subsys->count) {
		ret = subsys->desc->powerup(subsys->desc);
		if (ret) {
			dev_err(&subsys->dev, "%s powerup failed: %d\n",
				subsys->desc->name, ret);
			goto unlock;
		}
		WRITE_ONCE(subsys->state, SUBSYS_ONLINE);
		WRITE_ONCE(subsys->crashed, false);
	}
	subsys->count++;
unlock:
	mutex_unlock(&subsys->lock);
	return ret;
}

static void subsys_put(struct subsys_device *subsys)
{
	int ret;

	mutex_lock(&subsys->lock);
	if (WARN_ON(!subsys->count))
		goto unlock;

	if (--subsys->count)
		goto unlock;

	ret = subsys->desc->shutdown(subsys->desc, false);
	if (ret)
		dev_err(&subsys->dev, "%s shutdown failed: %d\n",
			subsys->desc->name, ret);
	WRITE_ONCE(subsys->state, SUBSYS_OFFLINE);
unlock:
	mutex_unlock(&subsys->lock);
}

static void subsys_restart_work(struct work_struct *work)
{
	struct subsys_device *subsys =
		container_of(work, struct subsys_device, restart_work);
	struct subsys_desc *desc = subsys->desc;
	int ret;

	mutex_lock(&subsys->lock);
	if (!subsys->count) {
		dev_info(&subsys->dev, "%s not in use, skipping restart\n",
			 desc->name);
		goto unlock;
	}

	ret = desc->shutdown(desc, true);
	WRITE_ONCE(subsys->state, SUBSYS_OFFLINE);
	if (ret) {
		dev_err(&subsys->dev, "%s shutdown failed: %d\n", desc->name,
			ret);
		goto unlock;
	}

	if (desc->ramdump) {
		ret = desc->ramdump(true, desc);
		if (ret)
			dev_warn(&subsys->dev, "%s ramdump failed: %d\n",
				 desc->name, ret);
	}

	ret = desc->powerup(desc);
	if (ret) {
		dev_err(&subsys->dev, "%s powerup failed: %d\n", desc->name,
			ret);
		goto unlock;
	}
	WRITE_ONCE(subsys->state, SUBSYS_ONLINE);
	WRITE_ONCE(subsys->crashed, false);
	dev_info(&subsys->dev, "%s restart completed\n", desc->name);
unlock:
	mutex_unlock(&subsys->lock);
}

int subsystem_restart_dev(struct subsys_device *subsys)
{
	enum subsys_restart_level level;

	if (IS_ERR_OR_NULL(subsys))
		return -EINVAL;

	level = READ_ONCE(subsys->restart_level);
	atomic_inc(&subsys->crash_count);
	dev_info(&subsys->dev, "restart requested for %s (crashed: %d), level %s\n",
		 subsys->desc->name, READ_ONCE(subsys->crashed),
		 restart_levels[level]);

	if (level == RESTART_SYSTEM)
		panic("subsys-restart: Resetting the SoC - %s crashed.",
		      subsys->desc->name);

	queue_work(system_long_wq, &subsys->restart_work);
	return 0;
}

void subsys_set_crash_status(struct subsys_device *subsys, bool crashed)
{
	if (!IS_ERR_OR_NULL(subsys))
		WRITE_ONCE(subsys->crashed, crashed);
}

static int subsys_device_open(struct inode *inode, struct file *file)
{
	struct subsys_device *subsys;
	unsigned int minor = iminor(inode);
	int ret;

	if (minor >= SUBSYS_MAX)
		return -ENODEV;

	mutex_lock(&subsys_table_lock);
	subsys = subsys_table[minor];
	if (subsys)
		get_device(&subsys->dev);
	mutex_unlock(&subsys_table_lock);
	if (!subsys)
		return -ENODEV;

	ret = subsys_get(subsys);
	if (ret) {
		put_device(&subsys->dev);
		return ret;
	}

	file->private_data = subsys;
	return 0;
}

static int subsys_device_release(struct inode *inode, struct file *file)
{
	struct subsys_device *subsys = file->private_data;

	subsys_put(subsys);
	put_device(&subsys->dev);
	return 0;
}

static const struct file_operations subsys_device_fops = {
	.owner = THIS_MODULE,
	.open = subsys_device_open,
	.release = subsys_device_release,
};

static void subsys_dev_release(struct device *dev)
{
	struct subsys_device *subsys = to_subsys(dev);

	ida_free(&subsys_ida, subsys->id);
	kfree(subsys);
}

struct subsys_device *subsys_register(struct subsys_desc *desc)
{
	struct subsys_device *subsys;
	dev_t devt;
	int ret;

	if (!desc || !desc->name || !desc->powerup || !desc->shutdown)
		return ERR_PTR(-EINVAL);

	subsys = kzalloc(sizeof(*subsys), GFP_KERNEL);
	if (!subsys)
		return ERR_PTR(-ENOMEM);

	subsys->id = ida_alloc_max(&subsys_ida, SUBSYS_MAX - 1, GFP_KERNEL);
	if (subsys->id < 0) {
		ret = subsys->id;
		kfree(subsys);
		return ERR_PTR(ret);
	}

	subsys->desc = desc;
	subsys->state = SUBSYS_OFFLINE;
	subsys->restart_level = RESTART_RELATED;
	mutex_init(&subsys->lock);
	INIT_WORK(&subsys->restart_work, subsys_restart_work);
	atomic_set(&subsys->crash_count, 0);

	device_initialize(&subsys->dev);
	subsys->dev.bus = &subsys_bus_type;
	subsys->dev.parent = desc->dev;
	subsys->dev.release = subsys_dev_release;
	ret = dev_set_name(&subsys->dev, "subsys%d", subsys->id);
	if (ret)
		goto err_put;

	ret = device_add(&subsys->dev);
	if (ret)
		goto err_put;

	devt = MKDEV(MAJOR(subsys_devt), subsys->id);
	subsys->cdev = cdev_alloc();
	if (!subsys->cdev) {
		ret = -ENOMEM;
		goto err_del;
	}
	subsys->cdev->ops = &subsys_device_fops;
	subsys->cdev->owner = THIS_MODULE;
	ret = cdev_add(subsys->cdev, devt, 1);
	if (ret) {
		kobject_put(&subsys->cdev->kobj);
		goto err_del;
	}

	subsys->char_dev = device_create(subsys_class, &subsys->dev, devt,
					 NULL, "subsys_%s", desc->name);
	if (IS_ERR(subsys->char_dev)) {
		ret = PTR_ERR(subsys->char_dev);
		goto err_cdev;
	}

	mutex_lock(&subsys_table_lock);
	subsys_table[subsys->id] = subsys;
	mutex_unlock(&subsys_table_lock);

	return subsys;

err_cdev:
	cdev_del(subsys->cdev);
err_del:
	device_del(&subsys->dev);
err_put:
	put_device(&subsys->dev);
	return ERR_PTR(ret);
}

void subsys_unregister(struct subsys_device *subsys)
{
	if (IS_ERR_OR_NULL(subsys))
		return;

	mutex_lock(&subsys_table_lock);
	subsys_table[subsys->id] = NULL;
	mutex_unlock(&subsys_table_lock);

	device_destroy(subsys_class, subsys->char_dev->devt);
	cdev_del(subsys->cdev);
	cancel_work_sync(&subsys->restart_work);
	device_unregister(&subsys->dev);
}

int msm_subsys_init(void)
{
	int ret;

	ret = bus_register(&subsys_bus_type);
	if (ret)
		return ret;

	ret = alloc_chrdev_region(&subsys_devt, 0, SUBSYS_MAX, "subsys");
	if (ret)
		goto err_bus;

	subsys_class = class_create("subsys");
	if (IS_ERR(subsys_class)) {
		ret = PTR_ERR(subsys_class);
		goto err_chrdev;
	}

	return 0;

err_chrdev:
	unregister_chrdev_region(subsys_devt, SUBSYS_MAX);
err_bus:
	bus_unregister(&subsys_bus_type);
	return ret;
}

void msm_subsys_exit(void)
{
	class_destroy(subsys_class);
	unregister_chrdev_region(subsys_devt, SUBSYS_MAX);
	bus_unregister(&subsys_bus_type);
}
