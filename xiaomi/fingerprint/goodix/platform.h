/*
 * platform indepent driver interface
 *
 * Coypritht (c) 2017 Goodix
 */
#define DEBUG

#include <linux/delay.h>
#include <linux/workqueue.h>
#include <linux/gpio/consumer.h>
#include <linux/regulator/consumer.h>
#include <linux/timer.h>
#include <linux/err.h>
#include <linux/mutex.h>

#include "gf_spi.h"

#if defined(USE_SPI_BUS)
#include <linux/spi/spi.h>
#include <linux/spi/spidev.h>
#elif defined(USE_PLATFORM_BUS)
#include <linux/platform_device.h>
#endif

#define FAIL (-1)

int gf_parse_dts(struct gf_dev *gf_dev)
{
#ifdef GF_PW_CTL
//	int rc = 0;
	struct device *dev = &gf_dev->spi->dev;
//	const char *name;
#if 0
	gf_dev->pwr_gpio = of_get_named_gpio(np, "power_enable", 0);
	if (gf_dev->pwr_gpio < 0) {
		pr_err("falied to get pwr_gpio!\n");
		return gf_dev->pwr_gpio;
	}

	rc = devm_gpio_request(dev, gf_dev->pwr_gpio, "power_enable");
	if (rc) {
		pr_err("failed to request power_enable, rc = %d\n", rc);
		goto err_pwr;
	}
	rc = gpio_direction_output(gf_dev->pwr_gpio, 1);
	if (rc) {
		pr_err("failed to request gpio_direction_output, rc = %d\n", rc);
		goto err_pwr;
	}
	printk("%d\n",gpio_get_value(gf_dev->pwr_gpio));
#endif
	#if 0 //trl add
	rc = of_property_read_string(np, "goodix-fp-ldo", &name);
	if (rc < 0){
		gf_dev->custom_ldo_name= NULL;
		printk("nod found goodix-fp-ldo\n");
		}
	else
		gf_dev->custom_ldo_name = name;
	#endif

  
	gf_dev->device_available = 1; 
	mdelay(10);  

	gf_dev->reset_gpiod = gpiod_get(dev, "reset", GPIOD_OUT_LOW);
	if (IS_ERR(gf_dev->reset_gpiod)) {
		int err = PTR_ERR(gf_dev->reset_gpiod);

		gf_dev->reset_gpiod = NULL;
		pr_err("failed to get reset gpio!\n");
		return err;
	}

	gf_dev->irq_gpiod = gpiod_get(dev, "irq", GPIOD_IN);
	if (IS_ERR(gf_dev->irq_gpiod)) {
		int err = PTR_ERR(gf_dev->irq_gpiod);

		gf_dev->irq_gpiod = NULL;
		gpiod_put(gf_dev->reset_gpiod);
		gf_dev->reset_gpiod = NULL;
		pr_err("failed to get irq gpio!\n");
		return err;
	}

	gf_dev->vreg = devm_regulator_get(&gf_dev->spi->dev, "fp_vdd_vreg");
	if (IS_ERR_OR_NULL(gf_dev->vreg)) {
		dev_err(&gf_dev->spi->dev,
			"fp_vdd_vreg regulator get failed!\n");
		gpiod_put(gf_dev->irq_gpiod);
		gf_dev->irq_gpiod = NULL;
		gpiod_put(gf_dev->reset_gpiod);
		gf_dev->reset_gpiod = NULL;
		return -EPERM;
	}
#endif


//err_pwr:
	//devm_gpio_free(dev, gf_dev->irq_gpio);
	return 0;
}

void gf_cleanup(struct gf_dev *gf_dev)
{
	pr_info("[info] %s\n", __func__);
	if (gf_dev->irq_gpiod) {
		gpiod_put(gf_dev->irq_gpiod);
		gf_dev->irq_gpiod = NULL;
		pr_info("remove irq_gpio success\n");
	}
	if (gf_dev->reset_gpiod) {
		gpiod_put(gf_dev->reset_gpiod);
		gf_dev->reset_gpiod = NULL;
		pr_info("remove reset_gpio success\n");
	}
#ifdef GF_PW_CTL
	if (gf_dev->pwr_gpiod) {
		gpiod_put(gf_dev->pwr_gpiod);
		gf_dev->pwr_gpiod = NULL;
		pr_info("remove pwr_gpio success\n");
	}
#endif
}

int gf_power_on(struct gf_dev *gf_dev)
{
#ifdef GF_PW_CTL

	/*if (gpio_is_valid(gf_dev->pwr_gpio)) {
		gpio_set_value(gf_dev->pwr_gpio, 1);
		pr_info("---- power on result: %d----\n", rc);
	} else {
		pr_info("%s: gpio_is_invalid\n", __func__);
	}*/
	int rc = 0;
	int voltage, enabled;
	pr_info("Try to enable fp_vdd_vreg\n");

	if (IS_ERR_OR_NULL(gf_dev->vreg)) {
		dev_err(&gf_dev->spi->dev,
			"fp_vdd_vreg regulator get failed!\n");
		return -EPERM;
	}
	if (regulator_is_enabled(gf_dev->vreg) > 0) {
		pr_info("fp_vdd_vreg is already enabled!\n");
	} else {
		rc = regulator_enable(gf_dev->vreg);
                msleep(10);
                gpiod_set_value(gf_dev->reset_gpiod, 1);
	}
	voltage = regulator_get_voltage(gf_dev->vreg);
	enabled = regulator_is_enabled(gf_dev->vreg);
	pr_info("%s, power enabled:%d cur voltage:%d !\n",__func__, enabled, voltage);
	return rc;

#endif
}

int gf_power_off(struct gf_dev *gf_dev)
{
#ifdef GF_PW_CTL
	/*if (gpio_is_valid(gf_dev->pwr_gpio)) {
		gpio_set_value(gf_dev->pwr_gpio, 0);
		pr_info("---- power off result: %d----\n", rc);
	} else {
		pr_info("%s: gpio_is_invalid\n", __func__);
	}*/

	int rc = 0;
	int voltage, enabled;
	pr_info("Try to enable fp_vdd_vreg\n");
	if (IS_ERR_OR_NULL(gf_dev->vreg)) {
		dev_err(&gf_dev->spi->dev,
			"fp_vdd_vreg regulator get failed!\n");
		return -EPERM;
	}

	if (regulator_is_enabled(gf_dev->vreg) <= 0) {
		pr_info("fp_vdd_vreg is not enabled!\n");
	} else {
		rc = regulator_disable(gf_dev->vreg);
                gpiod_set_value(gf_dev->reset_gpiod, 0);
	}
	voltage = regulator_get_voltage(gf_dev->vreg);
	enabled = regulator_is_enabled(gf_dev->vreg);
	pr_info("%s, power enabled:%d cur voltage:%d !\n",__func__, enabled, voltage);
	return rc;

#endif

}

int gf_hw_reset(struct gf_dev *gf_dev, unsigned int delay_ms)
{
	if (gf_dev == NULL) {
		pr_info("Input buff is NULL.\n");
		return -EPERM;
	}
	gpiod_set_value(gf_dev->reset_gpiod, 1);
	mdelay(3);
	gpiod_direction_output(gf_dev->reset_gpiod, 0);
	mdelay(3);
	gpiod_set_value(gf_dev->reset_gpiod, 1);
	mdelay(delay_ms);
	pr_info("%s success111\n", __func__);
	return 0;
}

int gf_irq_num(struct gf_dev *gf_dev)
{
	if (gf_dev == NULL) {
		pr_info("Input buff is NULL.\n");
		return -EPERM;
	} else {
		return gpiod_to_irq(gf_dev->irq_gpiod);
	}
}
