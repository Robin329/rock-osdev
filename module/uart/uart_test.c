#include <common.h>
#include "uart.h"
#include <module/uart.h>
#include <module/hwtest.h>

static int uart_register_dump_test(struct rock_uart *up)
{
	printf("            CPR:%#x\n", up->cpr);
	printf("            ver:%#x\n", up->ucv);
	printf("  peripheral_id:%#x\n", up->ctr);
	return 0;
}

int
	module_uart_test(int case_id, unsigned long *arg_list, int argc)
{
	switch (case_id) {
	case 0:
		return uart_register_dump_test((struct rock_uart *)UART_BASE);
	default:
		break;
	}

	return 0;
}


void module_uart_test_help(void)
{
	printf("uart test 0	 - printf & dump reg test\n");
}

#ifdef CONFIG_CMD_HWTEST
static int uart_hwtest_regs(int argc, char *const argv[])
{
	return uart_register_dump_test((struct rock_uart *)UART_BASE);
}

ROCK_HW_TEST(uart, regs, 0, 0, uart_hwtest_regs, "Dump the console UART registers");
#endif
