/* SPDX-License-Identifier: GPL-2.0+ */
#include <common.h>
#include <asm/cputype.h>
#include <asm/system.h>
#include <asm/sysreg.h>
#include <module/hwtest.h>
#include <module/hwtest_irq.h>

#include "arm-gic-v3.h"

#define TEST_SGI 7

static void count_sgi(void *arg)
{
	volatile unsigned int *count = arg;

	++*count;
}

static int gicv3_pending_test(int argc, char *const argv[])
{
	unsigned long flags;
	bool masked, set = false, after_clear = false;
	int rc;

	local_irq_save(flags);
	if (!hwtest_irq_idle(TEST_SGI, &masked)) {
		local_irq_restore(flags);
		printf("SGI %u is in use\n", TEST_SGI);
		return 1;
	}

	disable_irq(TEST_SGI);
	rc = irq_set_irqchip_state(TEST_SGI, IRQCHIP_STATE_PENDING, true);
	if (!rc)
		rc = irq_get_irqchip_state(TEST_SGI, IRQCHIP_STATE_PENDING, &set);
	if (irq_set_irqchip_state(TEST_SGI, IRQCHIP_STATE_PENDING, false) ||
	    irq_get_irqchip_state(TEST_SGI, IRQCHIP_STATE_PENDING, &after_clear))
		rc = 1;
	if (!masked)
		enable_irq(TEST_SGI);
	local_irq_restore(flags);

	if (rc || !set || after_clear) {
		printf("GICv3 pending FAIL: SGI %u set=%u after clear=%u\n",
		       TEST_SGI, set, after_clear);
		return 1;
	}
	printf("GICv3 pending PASS: SGI %u set and cleared while masked\n", TEST_SGI);
	return 0;
}

static int gicv3_sgi_test(int argc, char *const argv[])
{
	u64 mpidr = read_sysreg_s(SYS_MPIDR_EL1);
	unsigned int aff0 = MPIDR_AFFINITY_LEVEL(mpidr, 0);
	unsigned long flags, hz = get_tbclk();
	struct irq_handler_struct saved;
	volatile unsigned int count = 0;
	bool masked, pending = false, active = false, fired;
	u64 target;

	if (!hz || aff0 >= 16)
		return 1;

	target = ((u64)MPIDR_AFFINITY_LEVEL(mpidr, 3) << ICC_SGI1R_AFFINITY_3_SHIFT) |
		 ((u64)MPIDR_AFFINITY_LEVEL(mpidr, 2) << ICC_SGI1R_AFFINITY_2_SHIFT) |
		 ((u64)MPIDR_AFFINITY_LEVEL(mpidr, 1) << ICC_SGI1R_AFFINITY_1_SHIFT) |
		 ((u64)TEST_SGI << ICC_SGI1R_SGI_ID_SHIFT) | (1ULL << aff0);

	local_irq_save(flags);
	if (!hwtest_irq_idle(TEST_SGI, &masked)) {
		local_irq_restore(flags);
		printf("SGI %u is in use\n", TEST_SGI);
		return 1;
	}
	saved = irq_handler_tab[TEST_SGI];
	irq_install_handler(TEST_SGI, count_sgi, (void *)&count, 0);
	local_irq_enable();
	dsb();
	write_sysreg_s(target, SYS_ICC_SGI1R_EL1);
	isb();
	fired = hwtest_wait_irq(&count, hz / 10);
	local_irq_disable();

	disable_irq(TEST_SGI);
	irq_get_irqchip_state(TEST_SGI, IRQCHIP_STATE_PENDING, &pending);
	irq_get_irqchip_state(TEST_SGI, IRQCHIP_STATE_ACTIVE, &active);
	irq_set_irqchip_state(TEST_SGI, IRQCHIP_STATE_PENDING, false);
	irq_handler_tab[TEST_SGI] = saved;
	if (!masked)
		enable_irq(TEST_SGI);
	local_irq_restore(flags);

	if (!fired || count != 1 || pending || active) {
		printf("GICv3 SGI FAIL: count=%u pending=%u active=%u\n", count, pending, active);
		return 1;
	}
	printf("GICv3 SGI PASS: SGI %u delivered once and deactivated\n", TEST_SGI);
	return 0;
}

ROCK_HW_TEST(gicv3, pending, 0, 0, gicv3_pending_test, "Set and clear a masked SGI");
ROCK_HW_TEST(gicv3, sgi, 0, 0, gicv3_sgi_test, "Deliver a Group 1 SGI to this CPU");
