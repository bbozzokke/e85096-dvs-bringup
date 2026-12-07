// SPDX-License-Identifier: GPL-2.0
/*
 * LAB04 board info for running dvs.ko on the E850-96 vendor 5.10 kernel (Debian image of
 * docs/E85096-LINUX510-BOOT.md). Its DT has no DVS node, so this module does what the
 * mainline DT node does:
 *   - an I2C client "rc1s" on i2c-7 (HSI2C2 @138c0000, CN4 pins 13/14), address 0x10;
 *     the name matches dvs.ko's "nrv,rc1s" through i2c_of_match_device_sysfs()
 *   - reset-gpios = GPC0[2] (CN4 pin 12, DVS RSTN), active-low, via a gpiod lookup table
 *   - power (power=1, default): CAM_VDD_33 = PMIC vdd_ldo32 (CN4 pin 15) on while loaded.
 *     On the vendor 5.10 image only the camera power sequence turns it on, so without this the
 *     DVS has no supply (docs 11.17: modules/dvs-power did the same, but it also takes GPIO 110,
 *     which dvs.ko needs for RESET).
 * Load this first, then dvs.ko. Unload dvs.ko first. Do not load together with fimc-is.
 */
#include <linux/delay.h>
#include <linux/gpio/machine.h>
#include <linux/i2c.h>
#include <linux/module.h>
#include <linux/regulator/consumer.h>

static int bus = 7;
module_param(bus, int, 0444);
MODULE_PARM_DESC(bus, "I2C bus number of HSI2C2 (CN4); 7 on the vendor 5.10 kernel");
static ushort addr = 0x10;
module_param(addr, ushort, 0444);
MODULE_PARM_DESC(addr, "7-bit I2C address of the DVS (S5KRC1S: 0x10)");
static bool power = true;
module_param(power, bool, 0444);
MODULE_PARM_DESC(power, "keep CAM_VDD_33 (vdd_ldo32) on while loaded");

static struct regulator *vdd;

static char dev_id[16];
static struct gpiod_lookup_table dvs_gpios = {
	.table = {
		/* gpiochip label of the GPC0 bank on the Samsung pinctrl, line 2 */
		GPIO_LOOKUP("gpc0", 2, "reset", GPIO_ACTIVE_LOW),
		{ }
	},
};
static struct i2c_client *client;

static int __init dvs_board_init(void)
{
	struct i2c_board_info info = { I2C_BOARD_INFO("rc1s", 0) };
	struct i2c_adapter *adap;
	int ret;

	if (power) {
		vdd = regulator_get(NULL, "vdd_ldo32");
		if (IS_ERR(vdd))
			return PTR_ERR(vdd);
		ret = regulator_enable(vdd);
		if (ret) {
			regulator_put(vdd);
			return ret;
		}
		msleep(10);	/* supply settle before dvs.ko's RESET sequence */
		pr_info("dvs-e850-board: vdd_ldo32 on (%d uV)\n", regulator_get_voltage(vdd));
	}

	info.addr = addr;
	snprintf(dev_id, sizeof(dev_id), "%d-%04x", bus, addr);	/* = dev_name() of the client */
	dvs_gpios.dev_id = dev_id;
	gpiod_add_lookup_table(&dvs_gpios);

	adap = i2c_get_adapter(bus);
	if (!adap) {
		pr_err("dvs-e850-board: no i2c-%d\n", bus);
		ret = -ENODEV;
		goto err;
	}
	client = i2c_new_client_device(adap, &info);
	i2c_put_adapter(adap);
	if (IS_ERR(client)) {
		ret = PTR_ERR(client);
		goto err;
	}
	pr_info("dvs-e850-board: %s name rc1s, reset-gpios = gpc0 2 active-low\n", dev_id);
	return 0;
err:
	gpiod_remove_lookup_table(&dvs_gpios);
	if (vdd) {
		regulator_disable(vdd);
		regulator_put(vdd);
	}
	return ret;
}

static void __exit dvs_board_exit(void)
{
	i2c_unregister_device(client);	/* dvs.ko (if still bound) asserts RESET in remove */
	gpiod_remove_lookup_table(&dvs_gpios);
	if (vdd) {
		regulator_disable(vdd);
		regulator_put(vdd);
	}
	pr_info("dvs-e850-board: %s removed%s\n", dev_id, vdd ? ", vdd_ldo32 released" : "");
}

module_init(dvs_board_init);
module_exit(dvs_board_exit);
MODULE_DESCRIPTION("E850-96 vendor 5.10: board info (I2C client + RESET GPIO) for dvs.ko");
MODULE_LICENSE("GPL");
