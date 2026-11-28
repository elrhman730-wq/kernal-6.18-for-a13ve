/* SPDX-License-Identifier: GPL-2.0 */
#ifndef __LINUX_MFD_SM5714_PORT_H
#define __LINUX_MFD_SM5714_PORT_H

#include <linux/i2c.h>
#include <linux/irqdomain.h>
#include <linux/mfd/core.h>
#include <linux/regmap.h>
#include <linux/mutex.h>

#define SM5714_ADDR_CHG 0x49
#define SM5714_ADDR_MUIC 0x25
#define SM5714_ADDR_FG 0x71
#define SM5714_IRQ_COUNT 38
#define SM5714_IRQ_GROUPS 8

enum sm5714_irq_group {
	SM5714_MUIC_INT1, SM5714_MUIC_INT2,
	SM5714_CHG_INT1, SM5714_CHG_INT2, SM5714_CHG_INT3,
	SM5714_CHG_INT4, SM5714_CHG_INT5, SM5714_FG_INT,
};

struct sm5714 {
	struct device *dev;
	struct i2c_client *i2c, *muic, *fg;
	struct regmap *chg_map, *muic_map, *fg_map;
	struct irq_domain *domain;
	struct mutex irq_lock;
	int irq;
	u8 mask[SM5714_IRQ_GROUPS];
	u8 mask_cache[SM5714_IRQ_GROUPS];
	u16 fg_mask, fg_mask_cache;
};

int sm5714_irq_init(struct sm5714 *sm);
void sm5714_irq_exit(struct sm5714 *sm);
int sm5714_irq_get(struct sm5714 *sm, unsigned int hwirq);
#endif
