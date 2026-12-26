# Hardware tests

On the ROCK 5A console:

```text
hwtest list
hwtest list uart
hwtest uart regs
hwtest gicv3 regs
```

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
