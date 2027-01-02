#define DT_DRV_COMPAT zmk_behavior_advance36_led

#include <zephyr/kernel.h>
#include <zephyr/device.h>
#include <zephyr/drivers/gpio.h>
#include <zephyr/init.h>
#include <errno.h>

#include <drivers/behavior.h>
#include <zmk/behavior.h>
#include <zmk/keymap.h>

/* LEDs del ADVANCE36 */
#define LED1_NODE DT_NODELABEL(led1)
#define LED2_NODE DT_NODELABEL(led2)
#define LED3_NODE DT_NODELABEL(led3)
#define LED4_NODE DT_NODELABEL(led4)

static const struct gpio_dt_spec led1 =
    GPIO_DT_SPEC_GET(LED1_NODE, gpios);

static const struct gpio_dt_spec led2 =
    GPIO_DT_SPEC_GET(LED2_NODE, gpios);

static const struct gpio_dt_spec led3 =
    GPIO_DT_SPEC_GET(LED3_NODE, gpios);

static const struct gpio_dt_spec led4 =
    GPIO_DT_SPEC_GET(LED4_NODE, gpios);

/* Temporizador del LED1 */
static struct k_timer led_timer;
static int pattern_step;
static int pattern_mode;

/* Dos pares de destellos lentos */
static const uint32_t slow_pattern[] = {
    250, 250, 250, 650, 250, 250, 250
};

/* Dos pares de destellos rápidos */
static const uint32_t fast_pattern[] = {
    90, 120, 90, 300, 90, 120, 90
};

static void led_timer_handler(struct k_timer *timer)
{
    ARG_UNUSED(timer);

    if (pattern_step >= 7) {
        gpio_pin_set_dt(&led1, 0);
        return;
    }

    gpio_pin_set_dt(&led1, (pattern_step % 2) == 0);

    uint32_t delay;

    if (pattern_mode == 0) {
        delay = slow_pattern[pattern_step];
    } else {
        delay = fast_pattern[pattern_step];
    }

    pattern_step++;

    k_timer_start(&led_timer, K_MSEC(delay), K_NO_WAIT);
}

static void start_led_pattern(int mode)
{
    k_timer_stop(&led_timer);

    pattern_mode = mode;
    pattern_step = 0;

    gpio_pin_set_dt(&led1, 1);

    k_timer_start(
        &led_timer,
        K_MSEC(mode == 0 ? slow_pattern[0] : fast_pattern[0]),
        K_NO_WAIT
    );

    pattern_step = 1;
}

/* Comportamiento de selección de modo */
static int on_led_binding_pressed(
    struct zmk_behavior_binding *binding,
    struct zmk_behavior_binding_event event)
{
    ARG_UNUSED(event);

    int mode = binding->param1;

    if (mode > 1) {
        return ZMK_BEHAVIOR_OPAQUE;
    }

    /* Normal = capa 0; Juegos = capa 3 */
    zmk_keymap_layer_to(mode == 0 ? 0 : 3);

    start_led_pattern(mode);

    return ZMK_BEHAVIOR_OPAQUE;
}

static int on_led_binding_released(
    struct zmk_behavior_binding *binding,
    struct zmk_behavior_binding_event event)
{
    ARG_UNUSED(binding);
    ARG_UNUSED(event);

    return ZMK_BEHAVIOR_OPAQUE;
}

static const struct behavior_driver_api advance36_led_driver_api = {
    .binding_pressed = on_led_binding_pressed,
    .binding_released = on_led_binding_released,
};

BEHAVIOR_DT_INST_DEFINE(
    0,
    NULL,
    NULL,
    NULL,
    NULL,
    POST_KERNEL,
    CONFIG_KERNEL_INIT_PRIORITY_DEFAULT,
    &advance36_led_driver_api
);

/* Inicialización de los cuatro LEDs */
static int advance36_leds_init(void)
{
    if (!gpio_is_ready_dt(&led1) ||
        !gpio_is_ready_dt(&led2) ||
        !gpio_is_ready_dt(&led3) ||
        !gpio_is_ready_dt(&led4)) {
        return -ENODEV;
    }

    int ret;

    ret = gpio_pin_configure_dt(&led1, GPIO_OUTPUT_INACTIVE);
    if (ret < 0) return ret;

    ret = gpio_pin_configure_dt(&led2, GPIO_OUTPUT_INACTIVE);
    if (ret < 0) return ret;

    ret = gpio_pin_configure_dt(&led3, GPIO_OUTPUT_INACTIVE);
    if (ret < 0) return ret;

    ret = gpio_pin_configure_dt(&led4, GPIO_OUTPUT_INACTIVE);
    if (ret < 0) return ret;

    k_timer_init(&led_timer, led_timer_handler, NULL);

    return 0;
}

SYS_INIT(
    advance36_leds_init,
    APPLICATION,
    CONFIG_APPLICATION_INIT_PRIORITY
);
