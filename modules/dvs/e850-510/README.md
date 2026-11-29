# dvs.ko on the E850-96 vendor 5.10 kernel (lab 4 without the 7.2.8 image)

The lab driver `../src/main.c` targets Linux 7.2.8 with the DT in `dts/`. The Debian image of
`docs/E85096-LINUX510-BOOT.md` runs the vendor 5.10 kernel, whose DT has no DVS node. This directory
lets the same driver run there:

| File | What it does |
|---|---|
| `../src/main.c` | unchanged behaviour; `LINUX_VERSION_CODE` guards: `.probe_new` before 6.3, `int` remove before 6.1 |
| `dvs-e850-board.c` | board info instead of the DT node: I2C client `rc1s` on i2c-7 (HSI2C2, CN4 13/14) at 0x10 (matches `nrv,rc1s`), gpiod lookup `reset` = gpc0 line 2 (CN4 12) active-low, and CAM_VDD_33 (`vdd_ldo32`, CN4 15) on while loaded (`power=1`) |
| `build.sh` | out-of-tree build against the vendor 5.10 tree/output (`M=`; 5.10 kbuild has no `MO=`) |

```sh
bash modules/dvs/e850-510/build.sh ~/e850-510/kernel ~/e850-510/out   # -> out/ext-dvs/*.ko
# on the board (fimc-is / Pablo camera drivers NOT loaded: they use the same supply and RESET pin)
insmod dvs-e850-board.ko && insmod dvs.ko
dmesg | tail -20; ls /sys/bus/i2c/drivers/dvs/        # 7-0010
rmmod dvs && rmmod dvs_e850_board
```

Checked on a board without a DVS on CN4 (an OV5647 was attached): 7-0010 bound to `dvs`, probe and
RESET logs, with CAM_VDD_33 on 0x36 answers and 0x10 NACKs (`ret=-6`), retries 2/4/8 s, clean rmmod.
Not checked: the readback / `DVS ready` path with a sensor (expected 0xAA reads back 0x2A, then 0x55).
