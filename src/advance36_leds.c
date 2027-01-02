#include <zephyr/kernel.h>
#include <zephyr/device.h>
#include <zephyr/drivers/gpio.h>
#include <zephyr/sys/printk.h>

#define LED1_NODE DT_NODELABEL(led1)

static const struct gpio_dt_spec led1 =
    GPIO_DT_SPEC_GET(LED1_NODE, gpios);

int main(void)
{
    if (!gpio_is_ready_dt(&led1)) {
        return 0;
    }

    gpio_pin_configure_dt(&led1, GPIO_OUTPUT_INACTIVE);

    while (1) {
        gpio_pin_set_dt(&led1, 1);
        k_msleep(300);

        gpio_pin_set_dt(&led1, 0);
        k_msleep(300);
    }

    return 0;
}
