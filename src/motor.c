#include <stdio.h>
#include "driver/gpio.h"
#include "../include/common.h"
#include "../include/motor.h"
#include "../include/fila.h"

#define TAG "motor_rpm"

#define MOTOR_RPM_PIN      33
#define PULSES_PER_REV     2      

SemaphoreHandle_t motor_rpm_sem;

static uint64_t timestamps[2] = {0};
static float rpm = 0.0f;

static void IRAM_ATTR motor_rpm_interrupt_handler(void *args) {
    static BaseType_t xHigherPriorityTaskWoken = pdFALSE;
    xSemaphoreGiveFromISR(motor_rpm_sem, &xHigherPriorityTaskWoken);
    if (xHigherPriorityTaskWoken) portYIELD_FROM_ISR();
}

static void set_gpio_motor_rpm(void) {
    gpio_config_t cfg = {
        .pin_bit_mask = (1ULL << MOTOR_RPM_PIN),
        .mode = GPIO_MODE_INPUT,
        .pull_up_en = GPIO_PULLUP_ENABLE,
        .pull_down_en = GPIO_PULLDOWN_DISABLE,
        .intr_type = GPIO_INTR_NEGEDGE
    };
    esp_err_t err = gpio_config(&cfg);
    if (err != ESP_OK) {
        ESP_LOGE(TAG, "Erro ao configurar GPIO (%s)", esp_err_to_name(err));
    }
    gpio_install_isr_service(0);
    gpio_isr_handler_add(MOTOR_RPM_PIN, motor_rpm_interrupt_handler, NULL);
}

void motor_rpm_init(void *p1) {
    ESP_LOGI(TAG, "iniciando medicao de RPM...");

    motor_rpm_sem = xSemaphoreCreateCounting(PULSES_PER_REV, 0);
    if (!motor_rpm_sem) {
        ESP_LOGE(TAG, "erro ao criar semaforo");
        vTaskDelete(NULL);
        return;
    }

    set_gpio_motor_rpm();
    dataQueue dado_rpm;

    while (true) {
        // Espera dois pulsos
        xSemaphoreTake(motor_rpm_sem, portMAX_DELAY);
        timestamps[0] = esp_timer_get_time();
        xSemaphoreTake(motor_rpm_sem, portMAX_DELAY);
        timestamps[1] = esp_timer_get_timer();

        int64_t diff = timestamps[1] - timestamps[0];
        if (diff > 0) {
            rpm = (60000.0f) / (diff * PULSES_PER_REV);
            dado_rpm.rpm_motor = rpm;

            ESP_LOGI(TAG, "periodo %lld ms rpm: %.2f", diff, rpm);

            if (xQueueSend(fila_dados, &dados, pdMS_TO_TICKS(10)) != pdTRUE) {
                ESP_LOGW(TAG, "Fila cheia");
            }
        }
    }
}
