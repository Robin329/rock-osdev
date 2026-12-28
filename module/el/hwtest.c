/* SPDX-License-Identifier: GPL-2.0+ */
#include <common.h>
#include <asm/system.h>
#include <asm/sysreg.h>
#include <module/hwtest.h>

#define HCR_VM		BIT(0)
#define HCR_TGE		BIT(27)
#define HCR_E2H		BIT(34)

#define SAW_EL1		BIT(0)
#define SAW_EL0_SVC	BIT(1)
#define SAW_EL1_SVC	BIT(2)
#define SAW_EL2_HVC	BIT(3)

#define PSCI_VERSION_FID	0x84000000U

extern u32 rock_hwtest_psci_version(u32 function_id);
extern unsigned long rock_hwtest_el_roundtrip(unsigned long visit_el0);

static int el_current_test(int argc, char *const argv[])
{
	printf("Current exception level: EL%u\n", current_el());
	return 0;
}

static int el_roundtrip(bool visit_el0)
{
	unsigned long expected = SAW_EL1 | SAW_EL2_HVC;
	unsigned long observed;
	u64 hcr;

	if (current_el() != 2) {
		printf("EL round trip requires a RockOS console running at EL2\n");
		return 1;
	}

	hcr = read_sysreg(hcr_el2);
	if ((hcr & (HCR_VM | HCR_TGE | HCR_EL2_HCD_DIS | HCR_E2H)) ||
	    !(read_sysreg(spsel) & 1) ||
	    ((read_sysreg(sctlr_el1) | read_sysreg(sctlr_el2)) & CR_M)) {
		printf("EL round trip requires bare-metal AArch64 EL2 with HVC available\n");
		printf("HCR_EL2=%llx SCTLR_EL1=%llx SCTLR_EL2=%llx SPSel=%llu\n",
		       (unsigned long long)hcr,
		       (unsigned long long)read_sysreg(sctlr_el1),
		       (unsigned long long)read_sysreg(sctlr_el2),
		       (unsigned long long)read_sysreg(spsel));
		return 1;
	}

	if (visit_el0)
		expected |= SAW_EL0_SVC | SAW_EL1_SVC;
	observed = rock_hwtest_el_roundtrip(visit_el0);
	if (observed != expected || current_el() != 2) {
		printf("EL round trip FAIL: observed=%lx expected=%lx\n",
		       observed, expected);
		return 1;
	}

	if (visit_el0)
		printf("EL round trip PASS: EL2 -> EL1 -> EL0 -> EL1 -> EL2\n");
	else
		printf("EL round trip PASS: EL2 -> EL1 -> EL2\n");
	return 0;
}

static int el1_test(int argc, char *const argv[])
{
	return el_roundtrip(false);
}

static int el0_test(int argc, char *const argv[])
{
	return el_roundtrip(true);
}

static int el3_test(int argc, char *const argv[])
{
	u32 version;

	if (current_el() != 2) {
		printf("EL3 firmware call test requires EL2\n");
		return 1;
	}

	version = rock_hwtest_psci_version(PSCI_VERSION_FID);
	if ((s32)version < 0 || current_el() != 2) {
		printf("EL3 PSCI_VERSION FAIL: return value 0x%x\n", version);
		return 1;
	}
	printf("EL3 PSCI_VERSION PASS: EL2 -> BL31 -> EL2, PSCI %u.%u\n",
	       version >> 16, version & 0xffff);
	return 0;
}

ROCK_HW_TEST(el, current, 0, 0, el_current_test, "Read the current exception level");
ROCK_HW_TEST(el, el1, 0, 0, el1_test, "Round trip from EL2 through EL1 using HVC");
ROCK_HW_TEST(el, el0, 0, 0, el0_test, "Round trip via EL1 and EL0 using SVC/HVC");
ROCK_HW_TEST(el, el3, 0, 0, el3_test, "Call BL31 at EL3 using PSCI_VERSION");
