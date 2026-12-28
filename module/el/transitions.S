/* SPDX-License-Identifier: GPL-2.0+ */

	.equ	EL_DAIF_MASK,	0x3c0
	.equ	HCR_RW,		(1 << 31)
	.equ	EL1H,		0x5
	.equ	EC_SVC64,	0x15
	.equ	EC_HVC64,	0x16
	.equ	TEST_CALL,	0x524f
	.equ	TEST_ERROR,	0x4552

	.text
	.balign	4
	.global	rock_hwtest_psci_version
	.type	rock_hwtest_psci_version, %function
rock_hwtest_psci_version:
	/* PSCI_VERSION takes only the SMCCC function ID in w0. */
	mov	x1, xzr
	mov	x2, xzr
	mov	x3, xzr
	mov	x4, xzr
	mov	x5, xzr
	mov	x6, xzr
	mov	x7, xzr
	smc	#0
	ret
	.size	rock_hwtest_psci_version, . - rock_hwtest_psci_version

	.global	rock_hwtest_el_roundtrip
	.type	rock_hwtest_el_roundtrip, %function
rock_hwtest_el_roundtrip:
	/* Save the monitor context before redirecting either vector table. */
	mrs	x9, daif
	msr	daifset, #0xf
	sub	sp, sp, #96
	str	x9, [sp, #80]
	mrs	x9, hcr_el2
	str	x9, [sp, #88]
	/* EL2 can be AArch64 even when firmware left EL1 in AArch32. */
	orr	x9, x9, #HCR_RW
	msr	hcr_el2, x9
	mrs	x9, vbar_el2
	mrs	x10, vbar_el1
	stp	x9, x10, [sp, #0]
	mrs	x9, elr_el2
	mrs	x10, spsr_el2
	stp	x9, x10, [sp, #16]
	mrs	x9, elr_el1
	mrs	x10, spsr_el1
	stp	x9, x10, [sp, #32]
	mrs	x9, sp_el0
	mrs	x10, sp_el1
	stp	x9, x10, [sp, #48]
	mrs	x9, esr_el2
	mrs	x10, esr_el1
	stp	x9, x10, [sp, #64]

	/*
	 * Lower-level snippets are stackless. A valid stack is still provided
	 * for both lower levels and is restored along with the vector bases.
	 */
	mov	x9, sp
	msr	sp_el0, x9
	msr	sp_el1, x9
	adr	x9, .Lel2_vectors
	msr	vbar_el2, x9
	adr	x9, .Lel1_vectors
	msr	vbar_el1, x9
	mov	x7, x0			/* Whether to visit EL0. */
	mov	x8, #0			/* Observed transitions. */
	adr	x9, .Lenter_el1
	msr	elr_el2, x9
	mov	x9, #(EL_DAIF_MASK | EL1H)
	msr	spsr_el2, x9
	isb
	eret

.Lenter_el1:
	mrs	x9, CurrentEL
	cmp	x9, #4
	b.ne	.Lel1_error
	orr	x8, x8, #1
	cbz	x7, .Lreturn_from_el1
	adr	x9, .Lenter_el0
	msr	elr_el1, x9
	mov	x9, #EL_DAIF_MASK	/* EL0t. */
	msr	spsr_el1, x9
	isb
	eret

.Lenter_el0:
	svc	#TEST_CALL
	brk	#0

.Lel1_lower_sync:
	mrs	x9, esr_el1
	ubfx	x10, x9, #26, #6
	cmp	x10, #EC_SVC64
	b.ne	.Lel1_error
	and	x9, x9, #0xffff
	mov	x10, #TEST_CALL
	cmp	x9, x10
	b.ne	.Lel1_error
	/* CurrentEL is unavailable to EL0; the SVC exception proves its mode. */
	mrs	x9, spsr_el1
	tst	x9, #0x1f
	b.ne	.Lel1_error
	mrs	x9, CurrentEL
	cmp	x9, #4
	b.ne	.Lel1_error
	orr	x8, x8, #6

.Lreturn_from_el1:
	hvc	#TEST_CALL
	brk	#0

.Lel1_error:
	hvc	#TEST_ERROR
	brk	#0

.Lel2_lower_sync:
	mrs	x9, esr_el2
	ubfx	x10, x9, #26, #6
	cmp	x10, #EC_HVC64
	b.ne	.Lel2_error
	and	x9, x9, #0xffff
	mov	x10, #TEST_CALL
	cmp	x9, x10
	b.ne	.Lel2_error
	mrs	x9, spsr_el2
	and	x9, x9, #0x1f
	cmp	x9, #EL1H
	b.ne	.Lel2_error
	orr	x0, x8, #8
	b	.Lrestore_el2

.Lel2_error:
	mov	x0, #-1

.Lrestore_el2:
	ldp	x9, x10, [sp, #0]
	msr	vbar_el2, x9
	msr	vbar_el1, x10
	isb
	ldp	x9, x10, [sp, #16]
	msr	elr_el2, x9
	msr	spsr_el2, x10
	ldp	x9, x10, [sp, #32]
	msr	elr_el1, x9
	msr	spsr_el1, x10
	ldp	x9, x10, [sp, #48]
	msr	sp_el0, x9
	msr	sp_el1, x10
	ldp	x9, x10, [sp, #64]
	msr	esr_el2, x9
	msr	esr_el1, x10
	ldr	x10, [sp, #88]
	msr	hcr_el2, x10
	ldr	x9, [sp, #80]
	add	sp, sp, #96
	msr	daif, x9
	isb
	ret
	.size	rock_hwtest_el_roundtrip, . - rock_hwtest_el_roundtrip

	.macro	test_vectors name, lower_sync, other
	.balign	2048
\name:
	.rept	8
	b	\other
	.balign	128
	.endr
	b	\lower_sync
	.balign	128
	.rept	7
	b	\other
	.balign	128
	.endr
	.endm

	test_vectors .Lel1_vectors, .Lel1_lower_sync, .Lel1_error
	test_vectors .Lel2_vectors, .Lel2_lower_sync, .Lel2_error
