/* SPDX-License-Identifier: GPL-2.0+ */
#ifndef ROCK_HWTEST_IRQ_H
#define ROCK_HWTEST_IRQ_H

#include <irq_func.h>
#include <time.h>

/* Tests borrow an unused interrupt without disturbing other handlers. */
static inline bool hwtest_irq_idle(unsigned int irq, bool *masked)
{
	bool pending, active;

	return irq < MAX_IRQ_ID && !irq_handler_tab[irq].handler &&
		!irq_get_irqchip_state(irq, IRQCHIP_STATE_MASKED, masked) &&
		!irq_get_irqchip_state(irq, IRQCHIP_STATE_PENDING, &pending) && !pending &&
		!irq_get_irqchip_state(irq, IRQCHIP_STATE_ACTIVE, &active) && !active;
}

static inline bool hwtest_wait_irq(const volatile unsigned int *count, u64 ticks)
{
	u64 start = get_ticks();
	unsigned int attempt;

	/* The iteration limit also protects against a stopped counter. */
	for (attempt = 0; attempt < 5000000; attempt++) {
		if (*count)
			return true;
		if (get_ticks() - start >= ticks)
			break;
	}
	return false;
}

#endif
