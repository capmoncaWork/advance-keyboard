#define DT_DRV_COMPAT zmk_behavior_advance36_led

#include <zephyr/kernel.h>
#include <zephyr/device.h>
#include <zephyr/drivers/gpio.h>
#include <zephyr/init.h>
#include <zephyr/sys/util.h>
#include <errno.h>

#include <drivers/behavior.h>
#include <zmk/behavior.h>
#include <zmk/keymap.h>

#include <zmk/event_manager.h>
#include <zmk/events/hid_indicators_changed.h>
#include <zmk/events/battery_state_changed.h>
#include <zmk/battery.h>

/* =========================================================
 * GPIO DE LOS CUATRO LED
 * ========================================================= */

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

/* =========================================================
 * TEMPORIZADORES
 * ========================================================= */

static struct k_timer led1_timer;
static struct k_timer led3_timer;
static struct k_timer led4_timer;

/* =========================================================
 * ESTADOS
 * ========================================================= */

static int led1_step;
static int led1_mode;

static int led3_step;
static int led3_mode;

static int led4_step;
static bool led4_is_on;
static bool led4_startup_finished;
static bool led4_battery_known;
static bool led4_low_battery;

/* =========================================================
 * LED1: NORMAL Y JUEGOS
 * ========================================================= */

static const uint32_t led1_slow[] = {
    250, 250, 250, 650, 250, 250, 250
};

static const uint32_t led1_fast[] = {
    90, 120, 90, 300, 90, 120, 90
};

static void led1_timer_handler(struct k_timer *timer)
{
    ARG_UNUSED(timer);

    if (led1_step >= 7) {
        gpio_pin_set_dt(&led1, 0);
        return;
    }

    gpio_pin_set_dt(&led1, (led1_step % 2) == 0);

    uint32_t delay = led1_mode == 0
        ? led1_slow[led1_step]
        : led1_fast[led1_step];

    led1_step++;

    k_timer_start(&led1_timer, K_MSEC(delay), K_NO_WAIT);
}

static void start_led1_pattern(int mode)
{
    k_timer_stop(&led1_timer);

    led1_mode = mode;
    led1_step = 1;

    gpio_pin_set_dt(&led1, 1);

    k_timer_start(
        &led1_timer,
        K_MSEC(mode == 0 ? led1_slow[0] : led1_fast[0]),
        K_NO_WAIT
    );
}

/* =========================================================
 * LED3: USB Y BLUETOOTH
 * ========================================================= */

static const uint32_t led3_slow[] = {
    250, 250, 250, 650, 250, 250, 250
};

static const uint32_t led3_fast[] = {
    90, 120, 90, 300, 90, 120, 90
};

static void led3_timer_handler(struct k_timer *timer)
{
    ARG_UNUSED(timer);

    if (led3_step >= 7) {
        gpio_pin_set_dt(&led3, 0);
        return;
    }

    gpio_pin_set_dt(&led3, (led3_step % 2) == 0);

    uint32_t delay = led3_mode == 0
        ? led3_slow[led3_step]
        : led3_fast[led3_step];

    led3_step++;

    k_timer_start(&led3_timer, K_MSEC(delay), K_NO_WAIT);
}

static void start_led3_pattern(int mode)
{
    k_timer_stop(&led3_timer);

    led3_mode = mode;
    led3_step = 1;

    gpio_pin_set_dt(&led3, 1);

    k_timer_start(
        &led3_timer,
        K_MSEC(mode == 0 ? led3_slow[0] : led3_fast[0]),
        K_NO_WAIT
    );
}

/* =========================================================
 * LED4: DESTELLO DE INICIO Y ALERTA DE BATERÍA CRÍTICA
 *
 * Al encender: dos destellos y luego queda apagado.
 * Solo vuelve a parpadear si la batería baja de 10%.
 * ========================================================= */

static const uint32_t led4_startup[] = { 150, 250, 150 };

static void update_led4_battery(uint8_t percent)
{
    led4_battery_known = true;
    led4_low_battery = (percent < 10);

    if (!led4_startup_finished) {
        return;
    }

    k_timer_stop(&led4_timer);

    if (led4_low_battery) {
        led4_is_on = true;
        gpio_pin_set_dt(&led4, 1);
        k_timer_start(&led4_timer, K_MSEC(150), K_NO_WAIT);
    } else {
        led4_is_on = false;
        gpio_pin_set_dt(&led4, 0);
    }
}

static void led4_timer_handler(struct k_timer *timer)
{
    ARG_UNUSED(timer);

    if (!led4_startup_finished) {
        if (led4_step >= 3) {
            gpio_pin_set_dt(&led4, 0);
            led4_startup_finished = true;

            if (led4_battery_known && led4_low_battery) {
                led4_is_on = true;
                gpio_pin_set_dt(&led4, 1);
                k_timer_start(&led4_timer, K_MSEC(150), K_NO_WAIT);
            }
            return;
        }

        bool turn_on = (led4_step % 2) == 0;
        gpio_pin_set_dt(&led4, turn_on);
        uint32_t delay = led4_startup[led4_step];
        led4_step++;
        k_timer_start(&led4_timer, K_MSEC(delay), K_NO_WAIT);
        return;
    }

    if (!led4_low_battery) {
        led4_is_on = false;
        gpio_pin_set_dt(&led4, 0);
        return;
    }

    led4_is_on = !led4_is_on;
    gpio_pin_set_dt(&led4, led4_is_on);
    k_timer_start(&led4_timer, K_MSEC(led4_is_on ? 150 : 850), K_NO_WAIT);
}

/* =========================================================
 * EVENTOS HID Y BATERÍA
 * ========================================================= */

static int advance36_leds_listener(const zmk_event_t *eh)
{
    /* CAPS LOCK: LED2 */
    const struct zmk_hid_indicators_changed *hid_event =
        as_zmk_hid_indicators_changed(eh);

    if (hid_event != NULL) {

        /* Bit 1 = Caps Lock */
        bool caps_lock_on = (hid_event->indicators & BIT(1)) != 0;

        gpio_pin_set_dt(&led2, caps_lock_on ? 1 : 0);

        return 0;
    }

    /* BATERÍA: LED4 */
    const struct zmk_battery_state_changed *battery_event =
        as_zmk_battery_state_changed(eh);

    if (battery_event != NULL) {

        update_led4_battery(battery_event->state_of_charge);

        return 0;
    }

    return -ENOTSUP;
}

ZMK_LISTENER(advance36_leds, advance36_leds_listener);

ZMK_SUBSCRIPTION(advance36_leds, zmk_hid_indicators_changed);
ZMK_SUBSCRIPTION(advance36_leds, zmk_battery_state_changed);

/* =========================================================
 * COMPORTAMIENTO PERSONALIZADO
 *
 * 0 = Modo normal
 * 1 = Modo juegos
 * 2 = USB
 * 3 = Bluetooth
 * ========================================================= */

static int on_led_binding_pressed(
    struct zmk_behavior_binding *binding,
    struct zmk_behavior_binding_event event)
{
    ARG_UNUSED(event);

    int mode = binding->param1;

    switch (mode) {

    case 0:
        zmk_keymap_layer_to(0);
        start_led1_pattern(0);
        break;

    case 1:
        zmk_keymap_layer_to(3);
        start_led1_pattern(1);
        break;

    case 2:
        start_led3_pattern(0);
        break;

    case 3:
        start_led3_pattern(1);
        break;

    default:
        break;
    }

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

/* =========================================================
 * INICIALIZACIÓN
 * ========================================================= */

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

    k_timer_init(&led1_timer, led1_timer_handler, NULL);
    k_timer_init(&led3_timer, led3_timer_handler, NULL);
    k_timer_init(&led4_timer, led4_timer_handler, NULL);

    led4_startup_finished = false;
    led4_battery_known = false;
    led4_low_battery = false;
    led4_is_on = false;

    /* Dos destellos al encender */
    led4_step = 1;
    gpio_pin_set_dt(&led4, 1);

    k_timer_start(
        &led4_timer,
        K_MSEC(led4_startup[0]),
        K_NO_WAIT
    );

    return 0;
}

SYS_INIT(
    advance36_leds_init,
    APPLICATION,
    CONFIG_APPLICATION_INIT_PRIORITY
);
