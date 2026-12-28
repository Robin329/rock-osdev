# Hardware tests

On the ROCK 5A console:

```text
hwtest list
hwtest list uart
hwtest uart regs
hwtest gicv3 regs
hwtest gicv3 pending
hwtest gicv3 sgi
hwtest timer counter
hwtest timer irq
hwtest el current
hwtest el el1
hwtest el el0
hwtest el el3
```

`gicv3 pending` sets and clears a masked software-generated interrupt.
`gicv3 sgi` sends SGI 7 to the current CPU and checks that it runs exactly
once and deactivates. `timer counter` checks that the physical counter
advances and that a 1 ms software delay accounts for the expected ticks.
`timer irq` arms the EL2 physical timer for 10 ms and checks that PPI 26
fires exactly once. Interrupt tests borrow unused IRQs and restore their
state after the test.

`hwtest el current` prints the monitor's current exception level. The EL1
round trip uses ERET followed by HVC. The EL0 round trip also verifies the
origin of an SVC from EL0 using the saved exception state at EL1. Both
tests return to the EL2 console and restore the previous vector tables,
stack pointers and interrupt mask.
They require the bare-metal EL2 environment, translation disabled at
EL1 and EL2, and HVC enabled. `hwtest el el3` uses SMC to ask BL31 for
its PSCI version, then verifies a return to EL2. The service runs in BL31.

Each driver can register tests next to its implementation with
`ROCK_HW_TEST(module, name, min_args, max_args, callback, description)` from
`<module/hwtest.h>`. Use C identifiers for the module and test names. The
callback receives only test-specific arguments and returns zero on success.
Keep hardware initialization and argument parsing in the driver or test
callback. List operations do not invoke callbacks.

To add a driver, place its test source under `module/`, add its objects and
configuration to the existing Kbuild/Kconfig files, and add a descriptor for
each test. The linker collects the descriptors, so new drivers do not need
changes to `cmd/hwtest.c`.

The existing `uart test 0` and `gicv3 test 0` commands can still be used.
