// SPDX-License-Identifier: BSD-3-Clause

#include <bits.h>
#include <stdint.h>
#include <debug.h>
#include <target.h>

#include <libfdt.h>

#include "backlight.h"

/*
 * The PMI8950 WLED (WLED4) is on SPMI slave 3 (the PMIC is the only SPMI
 * device with a WLED peripheral). We deliberately do not call
 * qpnp_wled_init() here: stock aboot has already configured the current
 * limit, OVP, CABC and LAB/IBB regulators, and re-running the init sequence
 * would overwrite that setup.
 *
 * Only the brightness registers and the SYNC register are touched, so both
 * mainline qcom-wled and the downstream qpnp-wled driver can take over the
 * peripheral normally when Linux boots.
 */
#define PMI8950_WLED_SLAVE_ID	3

/* QPNP_WLED_MAX_STRINGS is 2 for msm8952, but PMI8950 has up to 4 strings */
#define WLED_MAX_STRINGS	4

#if WITH_DEV_QPNP_WLED && WITH_DEV_PMIC_PM8X41
#include <pm8x41_wled.h>
#include <qpnp_wled.h>

static void lk2nd_wled_dim_backlight(unsigned int percent)
{
	uint8_t curr_sink, mod, sync_mask;
	uint16_t max_level;
	unsigned int level;
	unsigned int i;

	if (!target_is_pmi_enabled())
		return;

	pm8x41_wled_config_slave_id(PMI8950_WLED_SLAVE_ID);

	/* aboot leaves WLED enabled; if it is not, leave everything alone */
	if (!(pm8x41_wled_reg_read(QPNP_WLED_EN_REG(QPNP_WLED_CTRL_BASE)) &
	      BIT(QPNP_WLED_EN_SHIFT)))
		return;

	curr_sink = pm8x41_wled_reg_read(QPNP_WLED_CURR_SINK_REG(QPNP_WLED_SINK_BASE));
	sync_mask = (curr_sink >> QPNP_WLED_CURR_SINK_SHIFT) & QPNP_WLED_SYNC;
	if (!sync_mask)
		return;

	mod = pm8x41_wled_reg_read(QPNP_WLED_MOD_REG(QPNP_WLED_SINK_BASE));
	if (mod & BIT(QPNP_WLED_DIM_RES_SHIFT))
		max_level = WLED_MAX_LEVEL_511;
	else
		max_level = WLED_MAX_LEVEL_4095;

	level = (max_level * percent) / 100;

	for (i = 0; i < WLED_MAX_STRINGS; i++) {
		if (!(sync_mask & BIT(i)))
			continue;

		pm8x41_wled_reg_write(QPNP_WLED_BRIGHT_LSB_REG(QPNP_WLED_SINK_BASE, i),
				      level & QPNP_WLED_BRIGHT_LSB_MASK);
		pm8x41_wled_reg_write(QPNP_WLED_BRIGHT_MSB_REG(QPNP_WLED_SINK_BASE, i),
				      (level >> QPNP_WLED_BRIGHT_MSB_SHIFT) &
				      QPNP_WLED_BRIGHT_MSB_MASK);
	}

	/* Latch the new brightness into all active strings */
	pm8x41_wled_reg_write(QPNP_WLED_SYNC_REG(QPNP_WLED_SINK_BASE), sync_mask);
	pm8x41_wled_reg_write(QPNP_WLED_SYNC_REG(QPNP_WLED_SINK_BASE), QPNP_WLED_SYNC_RESET);

	dprintf(INFO, "wled: dimmed backlight to %u/%u (%u%%, strings mask 0x%x)\n",
		level, max_level, percent, sync_mask);
}

void lk2nd_backlight_init(const void *dtb, int node)
{
	const fdt32_t *prop;
	unsigned int percent;
	int len;

	prop = fdt_getprop(dtb, node, "lk2nd,backlight-percent", &len);
	if (!prop || len != sizeof(*prop))
		return;

	percent = fdt32_to_cpu(*prop);
	if (percent < 1 || percent > 100) {
		dprintf(CRITICAL, "Invalid lk2nd,backlight-percent: %u\n", percent);
		return;
	}

	lk2nd_wled_dim_backlight(percent);
}
#else
void lk2nd_backlight_init(const void *dtb, int node)
{
}
#endif
