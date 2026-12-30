// SPDX-License-Identifier: GPL-2.0
/*
 * simpletmp - I2C driver for a TMP102-style temperature sensor.
 * The reading appears in /sys/class/hwmon/hwmonN/temp1_input (millidegrees C).
 * Written for kernel 6.8.
 */
#include <linux/err.h>
#include <linux/hwmon.h>
#include <linux/i2c.h>
#include <linux/mod_devicetable.h>
#include <linux/module.h>

#define REG_TEMP 0x00	/* 16 bits, MSB first; top 12 bits, 0.0625 C per step */

static umode_t st_is_visible(const void *data, enum hwmon_sensor_types type,
			     u32 attr, int channel)
{
	return 0444;
}

static int st_read(struct device *dev, enum hwmon_sensor_types type,
		   u32 attr, int channel, long *val)
{
	struct i2c_client *client = dev_get_drvdata(dev);
	int ret;
	s16 raw;

	if (type != hwmon_temp || attr != hwmon_temp_input)
		return -EOPNOTSUPP;

	/* SMBus words are LSB first; this sensor sends MSB first */
	ret = i2c_smbus_read_word_swapped(client, REG_TEMP);
	if (ret < 0)
		return ret;

	raw = ret;
	*val = (raw >> 4) * 625 / 10;	/* arithmetic shift keeps the sign */
	return 0;
}

static const struct hwmon_ops st_ops = {
	.is_visible = st_is_visible,
	.read = st_read,
};

static const struct hwmon_channel_info * const st_info[] = {
	HWMON_CHANNEL_INFO(temp, HWMON_T_INPUT),
	NULL
};

static const struct hwmon_chip_info st_chip = {
	.ops = &st_ops,
	.info = st_info,
};

static int st_probe(struct i2c_client *client)
{
	struct device *hwmon;
	int ret;

	if (!i2c_check_functionality(client->adapter,
				     I2C_FUNC_SMBUS_WORD_DATA))
		return -EOPNOTSUPP;

	/* make sure something answers at this address */
	ret = i2c_smbus_read_word_swapped(client, REG_TEMP);
	if (ret < 0)
		return ret;

	/* devm_: unregistered automatically when the device is removed */
	hwmon = devm_hwmon_device_register_with_info(&client->dev, "simpletmp",
						     client, &st_chip, NULL);
	if (IS_ERR(hwmon))
		return PTR_ERR(hwmon);

	dev_info(&client->dev, "sensor ready\n");
	return 0;
}

static const struct i2c_device_id st_id[] = {
	{ "simpletmp" },
	{ }
};
MODULE_DEVICE_TABLE(i2c, st_id);

static const struct of_device_id st_of_match[] = {
	{ .compatible = "example,simpletmp" },
	{ }
};
MODULE_DEVICE_TABLE(of, st_of_match);

static struct i2c_driver st_driver = {
	.driver = {
		.name = "simpletmp",
		.of_match_table = st_of_match,
	},
	.probe = st_probe,
	.id_table = st_id,
};
module_i2c_driver(st_driver);

MODULE_LICENSE("GPL");
MODULE_AUTHOR("Shivang Sharma");
MODULE_DESCRIPTION("Simple I2C temperature sensor driver");
