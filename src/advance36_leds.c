#define DT_DRV_COMPAT zmk_behavior_advance36_led

#include <zephyr/device.h>
#include <zephyr/kernel.h>
#include <zephyr/drivers/gpio.h>
#include <zephyr/devicetree.h>
#include <zephyr/sys/util.h>

#include <drivers/behavior.h>

#define LED1_NODE DT_NODELABEL(led1)

static const struct gpio_dt_spec led1 =
    GPIO_DT_SPEC_GET(LED1_NODE, gpios);

static struct k_work_delayable led_work;

static uint8_t pattern;
static uint8_t step;

static const uint16_t slow_pattern[] = {
    150, 250, 150, 650
};

static const uint16_t fast_pattern[] = {
    70, 100, 70, 300
};

static void led_work_handler(struct k_work *work)
{
    const uint16_t *timings;
    uint8_t count = 4;

    timings = pattern == 0 ? slow_pattern : fast_pattern;

    if (step >= count) {
        gpio_pin_set_dt(&led1, 0);
        return;
    }

    gpio_pin_set_dt(&led1, (step % 2) == 0);

    k_work_schedule(&led_work, K_MSEC(timings[step]));
    step++;
}

static int behavior_led_init(const struct device *dev)
{
    if (!gpio_is_ready_dt(&led1)) {
        return -ENODEV;
    }

    gpio_pin_configure_dt(&led1, GPIO_OUTPUT_INACTIVE);
    k_work_init_delayable(&led_work, led_work_handler);

    return 0;
}

static int behavior_led_pressed(
    struct zmk_behavior_binding *binding,
    struct zmk_behavior_binding_event event)
{
    pattern = binding->param1;
    step = 0;

    k_work_cancel_delayable(&led_work);
    gpio_pin_set_dt(&led1, 0);

    k_work_schedule(&led_work, K_MSEC(1));

    return ZMK_BEHAVIOR_OPAQUE;
}

static int behavior_led_released(
    struct zmk_behavior_binding *binding,
    struct zmk_behavior_binding_event event)
{
    return ZMK_BEHAVIOR_OPAQUE;
}

static const struct behavior_driver_api behavior_led_api = {
    .binding_pressed = behavior_led_pressed,
    .binding_released = behavior_led_released,
};

BEHAVIOR_DT_INST_DEFINE(
    0,
    behavior_led_init,
    NULL,
    NULL,
    NULL,
    POST_KERNEL,
    CONFIG_KERNEL_INIT_PRIORITY_DEFAULT,
    &behavior_led_api
);

SYS_INIT(advance36_leds_init, APPLICATION,
         CONFIG_APPLICATION_INIT_PRIORITY);
