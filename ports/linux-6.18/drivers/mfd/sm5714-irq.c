// SPDX-License-Identifier: GPL-2.0
/* SM5714 has three interrupt register banks on three I2C addresses. */
#include <linux/interrupt.h>
#include <linux/irq.h>
#include <linux/irqdomain.h>
#include <linux/mfd/sm5714-port.h>
#include <linux/module.h>

#define REG_INT_SOURCE 0x00
#define REG_CHG_INT1 0x01
#define REG_CHG_MASK1 0x07
#define REG_MUIC_INT1 0x01
#define REG_MUIC_MASK1 0x03
#define REG_FG_INT 0x02
#define REG_FG_MASK 0x04
#define SRC_MUIC BIT(0)
#define SRC_CHG BIT(1)
#define SRC_FG BIT(2)

struct sm5714_irq_desc { u8 group, bit; };
#define D(g, b) { .group = (g), .bit = BIT(b) }
static const struct sm5714_irq_desc sm5714_irqs[SM5714_IRQ_COUNT] = {
	/* MUIC INT1/2: logical IRQ 0..10 */
	[0] = D(SM5714_MUIC_INT1, 5), [1] = D(SM5714_MUIC_INT1, 4),
	[2] = D(SM5714_MUIC_INT1, 2), [3] = D(SM5714_MUIC_INT1, 1),
	[4] = D(SM5714_MUIC_INT1, 0), [5] = D(SM5714_MUIC_INT2, 5),
	[6] = D(SM5714_MUIC_INT2, 4), [7] = D(SM5714_MUIC_INT2, 3),
	[8] = D(SM5714_MUIC_INT2, 2), [9] = D(SM5714_MUIC_INT2, 1),
	[10] = D(SM5714_MUIC_INT2, 0),
	/* Charger INT1..5: logical IRQ 11..36 */
	[11] = D(SM5714_CHG_INT1, 3), [12] = D(SM5714_CHG_INT1, 2),
	[13] = D(SM5714_CHG_INT1, 1), [14] = D(SM5714_CHG_INT1, 0),
	[15] = D(SM5714_CHG_INT2, 7), [16] = D(SM5714_CHG_INT2, 6),
	[17] = D(SM5714_CHG_INT2, 5), [18] = D(SM5714_CHG_INT2, 4),
	[19] = D(SM5714_CHG_INT2, 3), [20] = D(SM5714_CHG_INT2, 2),
	[21] = D(SM5714_CHG_INT2, 1), [22] = D(SM5714_CHG_INT2, 0),
	[23] = D(SM5714_CHG_INT3, 7), [24] = D(SM5714_CHG_INT3, 6),
	[25] = D(SM5714_CHG_INT3, 5), [26] = D(SM5714_CHG_INT3, 4),
	[27] = D(SM5714_CHG_INT3, 3), [28] = D(SM5714_CHG_INT3, 2),
	[29] = D(SM5714_CHG_INT3, 1), [30] = D(SM5714_CHG_INT3, 0),
	[31] = D(SM5714_CHG_INT4, 7), [32] = D(SM5714_CHG_INT4, 1),
	[33] = D(SM5714_CHG_INT4, 0), [34] = D(SM5714_CHG_INT5, 6),
	[35] = D(SM5714_CHG_INT5, 1), [36] = D(SM5714_CHG_INT5, 0),
	[37] = D(SM5714_FG_INT, 0),
};
static const u8 mask_reg[SM5714_IRQ_GROUPS] = {
	[SM5714_MUIC_INT1] = REG_MUIC_MASK1,
	[SM5714_MUIC_INT2] = REG_MUIC_MASK1 + 1,
	[SM5714_CHG_INT1] = REG_CHG_MASK1,
	[SM5714_CHG_INT2] = REG_CHG_MASK1 + 1,
	[SM5714_CHG_INT3] = REG_CHG_MASK1 + 2,
	[SM5714_CHG_INT4] = REG_CHG_MASK1 + 3,
	[SM5714_CHG_INT5] = REG_CHG_MASK1 + 4,
	[SM5714_FG_INT] = REG_FG_MASK,
};

static struct regmap *sm5714_group_map(struct sm5714 *sm, unsigned int group)
{
	if (group <= SM5714_MUIC_INT2) return sm->muic_map;
	if (group <= SM5714_CHG_INT5) return sm->chg_map;
	return sm->fg_map;
}
static int sm5714_write_masks(struct sm5714 *sm)
{
	unsigned int i;
	int ret;
	for (i = 0; i < SM5714_IRQ_GROUPS - 1; i++) {
		if (sm->mask[i] == sm->mask_cache[i]) continue;
		ret = regmap_write(sm5714_group_map(sm, i), mask_reg[i], sm->mask[i]);
		if (ret) return ret;
		sm->mask_cache[i] = sm->mask[i];
	}
	if (sm->fg_mask != sm->fg_mask_cache) {
		ret = regmap_write(sm->fg_map, REG_FG_MASK, sm->fg_mask);
		if (ret) return ret;
		sm->fg_mask_cache = sm->fg_mask;
	}
	return 0;
}
static void sm5714_irq_mask(struct irq_data *d)
{
	struct sm5714 *sm = irq_data_get_irq_chip_data(d);
	const struct sm5714_irq_desc *desc = &sm5714_irqs[irqd_to_hwirq(d)];
	mutex_lock(&sm->irq_lock);
	if (desc->group == SM5714_FG_INT) sm->fg_mask |= desc->bit;
	else sm->mask[desc->group] |= desc->bit;
	sm5714_write_masks(sm);
	mutex_unlock(&sm->irq_lock);
}
static void sm5714_irq_unmask(struct irq_data *d)
{
	struct sm5714 *sm = irq_data_get_irq_chip_data(d);
	const struct sm5714_irq_desc *desc = &sm5714_irqs[irqd_to_hwirq(d)];
	mutex_lock(&sm->irq_lock);
	if (desc->group == SM5714_FG_INT) sm->fg_mask &= ~desc->bit;
	else sm->mask[desc->group] &= ~desc->bit;
	sm5714_write_masks(sm);
	mutex_unlock(&sm->irq_lock);
}
static struct irq_chip sm5714_irq_chip = {
	.name = "sm5714",
	.irq_mask = sm5714_irq_mask,
	.irq_unmask = sm5714_irq_unmask,
	.flags = IRQCHIP_SKIP_SET_WAKE,
};
static int sm5714_domain_map(struct irq_domain *domain, unsigned int virq,
			     irq_hw_number_t hwirq)
{
	struct sm5714 *sm = domain->host_data;
	irq_set_chip_data(virq, sm);
	irq_set_chip_and_handler(virq, &sm5714_irq_chip, handle_level_irq);
	irq_set_nested_thread(virq, 1);
	irq_set_noprobe(virq);
	return 0;
}
static const struct irq_domain_ops sm5714_domain_ops = {
	.map = sm5714_domain_map,
	.xlate = irq_domain_xlate_onecell,
};
int sm5714_irq_get(struct sm5714 *sm, unsigned int hwirq)
{
	if (hwirq >= SM5714_IRQ_COUNT) return -EINVAL;
	return irq_create_mapping(sm->domain, hwirq);
}
EXPORT_SYMBOL_GPL(sm5714_irq_get);

static irqreturn_t sm5714_irq_thread(int irq, void *data)
{
	struct sm5714 *sm = data;
	unsigned int source, val;
	u8 status[SM5714_IRQ_GROUPS] = { 0 };
	unsigned int i;
	int ret;

	ret = regmap_read(sm->chg_map, REG_INT_SOURCE, &source);
	if (ret) return IRQ_NONE;
	if (source & SRC_MUIC) {
		ret = regmap_bulk_read(sm->muic_map, REG_MUIC_INT1, &status[0], 2);
		if (ret) return IRQ_NONE;
	}
	if (source & SRC_CHG) {
		ret = regmap_bulk_read(sm->chg_map, REG_CHG_INT1, &status[2], 5);
		if (ret) return IRQ_NONE;
	}
	if (source & SRC_FG) {
		/* Mask FG while consuming its word-sized, read-to-clear status. */
		mutex_lock(&sm->irq_lock);
		ret = regmap_write(sm->fg_map, REG_FG_MASK, sm->fg_mask | BIT(7));
		if (!ret) ret = regmap_read(sm->fg_map, REG_FG_INT, &val);
		regmap_write(sm->fg_map, REG_FG_MASK, sm->fg_mask);
		mutex_unlock(&sm->irq_lock);
		if (ret) return IRQ_NONE;
		status[SM5714_FG_INT] = val & 0xff;
	}
	for (i = 0; i < SM5714_IRQ_GROUPS - 1; i++)
		status[i] &= ~READ_ONCE(sm->mask[i]);
	status[SM5714_FG_INT] &= ~(READ_ONCE(sm->fg_mask) & 0xff);
	for (i = 0; i < SM5714_IRQ_COUNT; i++) {
		const struct sm5714_irq_desc *d = &sm5714_irqs[i];
		if (status[d->group] & d->bit)
			handle_nested_irq(sm5714_irq_get(sm, i));
	}
	return IRQ_HANDLED;
}
int sm5714_irq_init(struct sm5714 *sm)
{
	unsigned int i;
	int ret;
	if (sm->irq <= 0) return -EINVAL;
	mutex_init(&sm->irq_lock);
	for (i = 0; i < SM5714_IRQ_GROUPS - 1; i++)
		sm->mask[i] = sm->mask_cache[i] = 0xff;
	sm->fg_mask = sm->fg_mask_cache = 0x000f;
	ret = sm5714_write_masks(sm);
	if (ret) return ret;
	sm->domain = irq_domain_add_linear(sm->dev->of_node, SM5714_IRQ_COUNT,
					   &sm5714_domain_ops, sm);
	if (!sm->domain) return -ENOMEM;
	ret = devm_request_threaded_irq(sm->dev, sm->irq, NULL,
			sm5714_irq_thread, IRQF_TRIGGER_LOW | IRQF_ONESHOT,
			dev_name(sm->dev), sm);
	if (ret) {
		irq_domain_remove(sm->domain);
		sm->domain = NULL;
		return ret;
	}
	return 0;
}
void sm5714_irq_exit(struct sm5714 *sm)
{
	if (sm->domain) {
		irq_domain_remove(sm->domain);
		sm->domain = NULL;
	}
}
