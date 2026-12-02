// SPDX-License-Identifier: GPL-2.0-only
/* MW12 board glue. Stock gpio_conf: green GPIO2, red GPIO3, active low.
 * Reuses the built-in GPIO and LED drivers; never accesses the PCIe reset bank.
 * This module can be replaced by ordinary gpio-leds DT nodes in a future image.
 */
#include <linux/err.h>
#include <linux/gpio/driver.h>
#include <linux/gpio/machine.h>
#include <linux/ioport.h>
#include <linux/leds.h>
#include <linux/module.h>
#include <linux/of.h>
#include <linux/platform_device.h>
#include <linux/property.h>

static struct platform_device *bank, *leds;
static const struct resource bank_resources[] = {
	DEFINE_RES_MEM(0x18003300, 0x1c),
};
static const struct property_entry bank_properties[] = {
	/* This MIPS kernel has no CONFIG_SWAP_IO_SPACE: readl/writel are native,
	 * matching stock ioal_socMem32. The generic ioread32be helper swaps readl,
	 * so the property selects native readl despite its little-endian name. */
	PROPERTY_ENTRY_BOOL("little-endian"),
	PROPERTY_ENTRY_U32("ngpios", 4),
	{ }
};
static struct gpiod_lookup_table led_gpios = {
	.dev_id = "leds-gpio.12",
	.table = {
		GPIO_LOOKUP_IDX("realtek-otto-gpio.12", 2, NULL, 0, GPIO_ACTIVE_LOW),
		GPIO_LOOKUP_IDX("realtek-otto-gpio.12", 3, NULL, 1, GPIO_ACTIVE_LOW),
		{ }
	}
};
static const struct gpio_led templates[] = {
	{ .name = "mw12:green:status", .gpio = -1,
	  .default_state = LEDS_GPIO_DEFSTATE_OFF },
	{ .name = "mw12:red:status", .gpio = -1,
	  .default_state = LEDS_GPIO_DEFSTATE_ON },
};
static const struct gpio_led_platform_data led_data = {
	.num_leds = ARRAY_SIZE(templates), .leds = templates,
};
static int match_parent(struct gpio_chip *gc, const void *data)
{
	return gc->parent == data;
}
static int __init mw12_status_leds_init(void)
{
	const struct platform_device_info info = {
		.name = "realtek-otto-gpio", .id = 12,
		.res = bank_resources, .num_res = ARRAY_SIZE(bank_resources),
		.properties = bank_properties,
	};
	struct gpio_device *gdev;
	int ret;
	if (!of_machine_is_compatible("tenda,mw12-ram"))
		return -ENODEV;
	bank = platform_device_register_full(&info);
	if (IS_ERR(bank))
		return PTR_ERR(bank);
	/* An unavailable provider must fail before attempting LED registration. */
	gdev = gpio_device_find(&bank->dev, match_parent);
	if (!gdev) {
		ret = -ENODEV;
		goto remove_bank;
	}
	gpio_device_put(gdev);
	gpiod_add_lookup_table(&led_gpios);
	leds = platform_device_register_data(NULL, "leds-gpio", 12,
					  &led_data, sizeof(led_data));
	if (IS_ERR(leds)) {
		ret = PTR_ERR(leds);
		gpiod_remove_lookup_table(&led_gpios);
		goto remove_bank;
	}
	if (!platform_get_drvdata(leds)) {
		ret = -ENODEV;
		platform_device_unregister(leds);
		gpiod_remove_lookup_table(&led_gpios);
		goto remove_bank;
	}
	pr_info("MW12 status LEDs: green GPIO2, red GPIO3, active low\n");
	return 0;
remove_bank:
	platform_device_unregister(bank);
	return ret;
}
static void __exit mw12_status_leds_exit(void)
{
	platform_device_unregister(leds);
	gpiod_remove_lookup_table(&led_gpios);
	platform_device_unregister(bank);
}
module_init(mw12_status_leds_init);
module_exit(mw12_status_leds_exit);
MODULE_LICENSE("GPL");
MODULE_DESCRIPTION("Tenda MW12 front status LEDs using standard GPIO/LED drivers");
