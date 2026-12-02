#include "direccionales.h"
#include "driver/gpio.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"

static void direccionales_task(void *pvParameters) {
    bool estado_led = false;
    int contador_ms = 0;
    const int paso_ms = 50;

    while (1) {
        // Todos los switches (con pull-up externo o interno) leen 0 al activarse
        bool intermitentes = (gpio_get_level(PIN_BTN_INTERMIT) == 0);
        bool izquierda     = (gpio_get_level(PIN_SW_DIR_IZQ) == 0);
        bool derecha       = (gpio_get_level(PIN_SW_DIR_DER) == 0);

        if (intermitentes || izquierda || derecha) {
            if (contador_ms == 0) {
                estado_led = !estado_led;
            }
            contador_ms += paso_ms;
            if (contador_ms >= TIEMPO_PARPADEO_MS) {
                contador_ms = 0;
            }
        } else {
            estado_led = false;
            contador_ms = 0;
        }

        // Prioridad: 1. Intermitentes, 2. Izquierda, 3. Derecha
        if (intermitentes) {
            gpio_set_level(PIN_LED_DIR_IZQ, estado_led);
            gpio_set_level(PIN_LED_DIR_DER, estado_led);
        } else if (izquierda) {
            gpio_set_level(PIN_LED_DIR_IZQ, estado_led);
            gpio_set_level(PIN_LED_DIR_DER, 0);
        } else if (derecha) {
            gpio_set_level(PIN_LED_DIR_IZQ, 0);
            gpio_set_level(PIN_LED_DIR_DER, estado_led);
        } else {
            gpio_set_level(PIN_LED_DIR_IZQ, 0);
            gpio_set_level(PIN_LED_DIR_DER, 0);
        }

        vTaskDelay(pdMS_TO_TICKS(paso_ms));
    }
}

void direccionales_init(void) {
    // 1. Configurar LEDs como salidas (GPIO 19 y 21)
    gpio_config_t io_out = {
        .pin_bit_mask = (1ULL << PIN_LED_DIR_IZQ) | (1ULL << PIN_LED_DIR_DER),
        .mode = GPIO_MODE_OUTPUT,
        .pull_up_en = GPIO_PULLUP_DISABLE,
        .pull_down_en = GPIO_PULLDOWN_DISABLE,
        .intr_type = GPIO_INTR_DISABLE
    };
    gpio_config(&io_out);

    // 2. Configurar Intermitentes (GPIO 27) con Pull-Up interno
    gpio_config_t io_in_pullup = {
        .pin_bit_mask = (1ULL << PIN_BTN_INTERMIT),
        .mode = GPIO_MODE_INPUT,
        .pull_up_en = GPIO_PULLUP_ENABLE,
        .pull_down_en = GPIO_PULLDOWN_DISABLE,
        .intr_type = GPIO_INTR_DISABLE
    };
    gpio_config(&io_in_pullup);

    // 3. Configurar Direccionales (GPIO 35 y 36) sin Pull-Up interno (usan resistencia externa 10k)
    gpio_config_t io_in_ext = {
        .pin_bit_mask = (1ULL << PIN_SW_DIR_IZQ) | (1ULL << PIN_SW_DIR_DER),
        .mode = GPIO_MODE_INPUT,
        .pull_up_en = GPIO_PULLUP_DISABLE,
        .pull_down_en = GPIO_PULLDOWN_DISABLE,
        .intr_type = GPIO_INTR_DISABLE
    };
    gpio_config(&io_in_ext);

    // 4. Crear la tarea independiente en FreeRTOS
    xTaskCreate(direccionales_task, "direccionales_task", 2048, NULL, 5, NULL);
}