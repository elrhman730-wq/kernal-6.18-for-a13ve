/* SPDX-License-Identifier: GPL-2.0-only */
#ifndef _LINUX_MFD_SM5714_H
#define _LINUX_MFD_SM5714_H

#include <linux/irqdomain.h>
#include <linux/device.h>
#include <linux/mutex.h>
#include <linux/regmap.h>
#include <linux/types.h>

struct device;

struct sm5714 {
	struct device *dev;
	struct regmap *charger_regmap;
	struct regmap *muic_regmap;
	struct regmap *fg_regmap;
	struct irq_domain *irq_domain;
	int irq;
	struct mutex irq_lock;
	unsigned int irq_masks[8];
};

#endif /* _LINUX_MFD_SM5714_H */
