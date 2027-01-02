#include <zephyr/kernel.h>
#include <zephyr/init.h>

/*
 * ADVANCE36 LED Controller
 *
 * Etapa inicial:
 * Verificar la integración del módulo personalizado
 * con ZMK v0.3 y Zephyr.
 *
 * El control de los cuatro LEDs se añadirá
 * en las siguientes etapas.
 */

static int advance36_leds_init(void)
{
    return 0;
}

SYS_INIT(advance36_leds_init,
         APPLICATION,
         CONFIG_APPLICATION_INIT_PRIORITY);
