// SPDX-License-Identifier: GPL-2.0-only
/*
 * Minimal upstream compatibility hooks for the Novatek NT36523 core.
 *
 * Samsung sec_cmd/sysfs diagnostics are intentionally excluded. The
 * touchscreen data path, SPI transport, IRQ handling and firmware loading
 * remain in nt36xxx.c / nt36xxx_fw_update.c.
 */
#include "nt36xxx.h"

int nvt_ts_sec_fn_init(struct nvt_ts_data *ts)
{
	return 0;
}

void nvt_ts_sec_fn_remove(struct nvt_ts_data *ts)
{
}
