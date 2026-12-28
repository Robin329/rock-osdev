/* SPDX-License-Identifier: GPL-2.0+ */
#include <common.h>
#include <asm/system.h>
#include <asm/sysreg.h>
#include <linux/delay.h>
#include <module/hwtest.h>
#include <module/hwtest_irq.h>

#define COUNTER_DELAY_US 1000U
#define TEST_TIMER_DELAY_MS 10U
/* RK3588S hyp-phys interrupt, GIC PPI index 10 (INTID 26). */
#define TEST_TIMER_IRQ 26

struct timer_test_result {
	volatile unsigned int count;
	u64 fired_at;
};

static int timer_counter_test(int argc, char *const argv[])
{
	unsigned long hz = get_tbclk();
	u64 start, elapsed, expected;
	bool advancing = false;
	unsigned int i;

	if (!hz) {
		printf("Timer counter FAIL: CNTFRQ_EL0 is zero\n");
		return 1;
	}

	start = get_ticks();
	for (i = 0; i < 1000; i++) {
		if (get_ticks() > start) {
			advancing = true;
			break;
		}
	}
	if (!advancing) {
		printf("Timer counter FAIL: counter did not advance\n");
		return 1;
	}

	expected = (u64)hz * COUNTER_DELAY_US / 1000000;
	start = get_ticks();
	udelay(COUNTER_DELAY_US);
	elapsed = get_ticks() - start;
	if (!expected || elapsed < expected || elapsed > expected * 5) {
		printf("Timer counter FAIL: %llu ticks, expected %llu or more\n",
		       (unsigned long long)elapsed, (unsigned long long)expected);
		return 1;
	}
	printf("Timer counter PASS: %lu Hz, %u us delay measured %llu ticks\n",
	       hz, COUNTER_DELAY_US, (unsigned long long)elapsed);
	return 0;
}

static void timer_test_handler(void *arg)
{
	struct timer_test_result *result = arg;

	/* Deassert the level-triggered interrupt before the GIC deactivates it. */
	write_cnthp_ctl_el2(0);
	isb();
	result->fired_at = read_cntpct_el0();
	result->count++;
}

static int timer_irq_test(int argc, char *const argv[])
{
	struct timer_test_result result = { 0 };
	struct irq_handler_struct saved;
	unsigned long flags, hz = get_tbclk();
	u64 control, compare, start, period, elapsed;
	bool fired, masked, pending = false, enabled_mask = false;
	u64 status, highest;

	if (current_el() != 2 || !hz) {
		printf("Timer IRQ requires EL2 and a configured counter frequency\n");
		return 1;
	}

	local_irq_save(flags);
	control = read_cnthp_ctl_el2();
	if ((control & CNTP_CTL_ENABLE_SHIFT) || !hwtest_irq_idle(TEST_TIMER_IRQ, &masked)) {
		local_irq_restore(flags);
		printf("EL2 physical timer or PPI %u is in use\n", TEST_TIMER_IRQ);
		return 1;
	}
	compare = read_cnthp_cval_el2();
	saved = irq_handler_tab[TEST_TIMER_IRQ];
	irq_install_handler(TEST_TIMER_IRQ, timer_test_handler, &result, 0);

	period = (u64)hz * TEST_TIMER_DELAY_MS / 1000;
	start = read_cntpct_el0();
	write_cnthp_cval_el2(start + period);
	write_cnthp_ctl_el2(CNTP_CTL_ENABLE_SHIFT);
	isb();
	local_irq_enable();
	fired = hwtest_wait_irq(&result.count, hz / 10);
	local_irq_disable();
	status = read_cnthp_ctl_el2();
	highest = read_sysreg_s(SYS_ICC_HPPIR1_EL1);
	irq_get_irqchip_state(TEST_TIMER_IRQ, IRQCHIP_STATE_PENDING, &pending);
	irq_get_irqchip_state(TEST_TIMER_IRQ, IRQCHIP_STATE_MASKED, &enabled_mask);

	write_cnthp_ctl_el2(0);
	isb();
	disable_irq(TEST_TIMER_IRQ);
	irq_set_irqchip_state(TEST_TIMER_IRQ, IRQCHIP_STATE_PENDING, false);
	irq_handler_tab[TEST_TIMER_IRQ] = saved;
	if (!masked)
		enable_irq(TEST_TIMER_IRQ);
	write_cnthp_cval_el2(compare);
	write_cnthp_ctl_el2(control & CNTP_CTL_IMASK_SHIFT);
	isb();
	local_irq_restore(flags);

	elapsed = fired ? result.fired_at - start : 0;
	if (!fired || result.count != 1 || elapsed < period || elapsed > hz / 10) {
		printf("Timer IRQ FAIL: PPI %u count=%u ticks=%llu\n",
		       TEST_TIMER_IRQ, result.count, (unsigned long long)elapsed);
		printf("CNTHP_CTL=0x%llx HPPIR1=%llu pending=%u masked=%u\n",
		       (unsigned long long)status, (unsigned long long)highest,
		       pending, enabled_mask);
		return 1;
	}
	printf("Timer IRQ PASS: PPI %u delivered once after %llu ticks (%u ms requested)\n",
	       TEST_TIMER_IRQ, (unsigned long long)elapsed, TEST_TIMER_DELAY_MS);
	return 0;
}

ROCK_HW_TEST(timer, counter, 0, 0, timer_counter_test, "Check the Arm counter and udelay");
ROCK_HW_TEST(timer, irq, 0, 0, timer_irq_test, "Deliver the EL2 physical timer interrupt");
