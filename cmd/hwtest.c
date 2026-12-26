/* SPDX-License-Identifier: GPL-2.0 */
#include <common.h>
#include <command.h>
#include <linux/string.h>
#include <module/hwtest.h>

static int do_hwtest(cmd_tbl_t *cmdtp, int flag, int argc, char *const argv[])
{
	const struct rock_hw_test *test = ll_entry_start(struct rock_hw_test, hwtest);
	const struct rock_hw_test *end = ll_entry_end(struct rock_hw_test, hwtest);
	bool list = argc == 1 || !strcmp(argv[1], "list");
	bool found = false;

	if (list) {
		if (argc > 3)
			return CMD_RET_USAGE;
		for (; test < end; test++) {
			if (argc == 3 && strcmp(test->module, argv[2]))
				continue;
			printf("%s %s - %s\n", test->module, test->name,
			       test->description);
			found = true;
		}
		if (!found)
			printf("No matching hardware tests.\n");
		return found || argc < 3 ? CMD_RET_SUCCESS : CMD_RET_FAILURE;
	}

	if (argc < 3)
		return CMD_RET_USAGE;

	for (; test < end; test++) {
		unsigned int args = argc - 3;

		if (strcmp(test->module, argv[1]) || strcmp(test->name, argv[2]))
			continue;
		if (args < test->min_args || args > test->max_args) {
			printf("%s %s expects %u to %u arguments\n",
			       test->module, test->name, test->min_args,
			       test->max_args);
			return CMD_RET_FAILURE;
		}
		if (test->run(argc - 3, argv + 3)) {
			printf("%s %s failed\n", test->module, test->name);
			return CMD_RET_FAILURE;
		}
		return CMD_RET_SUCCESS;
	}
	printf("Unknown hardware test. Use 'hwtest list'.\n");
	return CMD_RET_FAILURE;
}

ROCK_CMD(hwtest, CONFIG_SYS_MAXARGS, 0, do_hwtest, "list or run hardware tests",
	 "list [module]\n"
	 "hwtest <module> <test> [args...]");
