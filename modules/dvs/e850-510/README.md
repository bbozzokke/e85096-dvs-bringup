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

Checked on the board (vendor 5.10.157, Debian 12):

- Without a DVS on CN4 (an OV5647 was attached): 7-0010 bound to `dvs`, probe and RESET logs, with
  CAM_VDD_33 on 0x36 answers and 0x10 NACKs (`ret=-6`), retries 2/4/8 s, clean rmmod.
- With the S5KRC1S on CN4 (2026-12-07): `i2cdetect -y -r 7` shows 0x10 and 0x36, `0x3915 = 0x24`, and

```text
dvs 7-0010: [LAB01 bbozzokke] wrote=0xaa read=0x2a
dvs 7-0010: [LAB01 bbozzokke] DVS not ready (ret=0); retry in 2000 ms
dvs 7-0010: [LAB01 bbozzokke] wrote=0x55 read=0x55
dvs 7-0010: DVS ready: I2C response verified (0x303B=0x55)
```

  (bit 7 of 0x303B does not take the write, so 0xAA reads back 0x2A and the retry with 0x55 passes.)

Not checked: the 7.2.8 DT path (`0-0010`) on this board.
