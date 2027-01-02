#include <zephyr/kernel.h>
#include <zephyr/device.h>
#include <zephyr/drivers/gpio.h>
#include <zephyr/init.h>
#include <errno.h>
#include <stdbool.h>

#define LED1_NODE DT_NODELABEL(led1)

static const struct gpio_dt_spec led1 =
    GPIO_DT_SPEC_GET(LED1_NODE, gpios);

static struct k_timer led_timer;
static bool led_state = false;

static void led_timer_handler(struct k_timer *timer)
{
    ARG_UNUSED(timer);

    led_state = !led_state;
    gpio_pin_set_dt(&led1, led_state);
}

static int advance36_leds_init(void)
{
    if (!gpio_is_ready_dt(&led1)) {
        return -ENODEV;
    }

    int ret = gpio_pin_configure_dt(&led1, GPIO_OUTPUT_INACTIVE);

    if (ret < 0) {
        return ret;
    }

    k_timer_init(&led_timer, led_timer_handler, NULL);
    k_timer_start(&led_timer, K_MSEC(500), K_MSEC(500));

    return 0;
}

SYS_INIT(advance36_leds_init, APPLICATION, CONFIG_APPLICATION_INIT_PRIORITY);
