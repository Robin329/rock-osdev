/* SPDX-License-Identifier: GPL-2.0 */
#ifndef ROCK_HWTEST_H
#define ROCK_HWTEST_H

#include <linker_lists.h>

struct rock_hw_test {
	const char *module;
	const char *name;
	const char *description;
	unsigned int min_args;
	unsigned int max_args;
	int (*run)(int argc, char *const argv[]);
};

#ifdef CONFIG_CMD_HWTEST
#define ROCK_HW_TEST(_module, _name, _min, _max, _run, _description) \
	ll_entry_declare(struct rock_hw_test, _module##_##_name, hwtest) = { \
		.module = #_module, .name = #_name, .description = _description, \
		.min_args = _min, .max_args = _max, .run = _run, \
	}
#else
#define ROCK_HW_TEST(_module, _name, _min, _max, _run, _description)
#endif

#endif
