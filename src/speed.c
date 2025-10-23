// Include Padrão
#include <stdio.h>
#include "../include/common.h"
#include "../include/speed.h"
#include "../include/fila.h"

// Include Driver 
#include "driver/gpio.h"

// GPIOs do Sensor Indutivo
#define SENSOR_INPUT_PIN GPIO_NUM_15

// Macros invariaveis
#define N_DENTES 23
#define DIAMETRO_RODA_METROS 0.6f
#define PI 3.14159265f

// TAG para depuração
static const char *TAG = "rpm_speed";

// Variáveis para a obtenção da velocidade angular do motor
volatile uint32_t pulsos = 0;

// Força o armazenamento da variável na memória IRAM e não na Flash
void IRAM_ATTR speed_conta_pulsos(void *args){
    
    taskENTER_CRITICAL();
    pulsos++;
    taskEXIT_CRITICAL();
}

// Iniciação da GPIO do sensor indutivo
void init_speed_gpio(){

    // Configuração comum as GPIOs
    gpio_config_t speed_gpio_config = {
        .intr_type = GPIO_INTR_NEGEDGE,
        .mode = GPIO_MODE_INPUT, // Entrada de sinal
        .pin_bit_mask = (1 << SENSOR_INPUT_PIN),
        .pull_up_en = GPIO_PULLUP_ENABLE, // GPIO_PULLUP_ENABLE = 1
        .pull_down_en = GPIO_PULLDOWN_DISABLE, // GPIO_PULDOWN_DISABLE = 0
    };
    gpio_config(&speed_gpio_config);

    esp_err_t erro = gpio_install_isr_service(ESP_INTR_FLAG_IRAM);
        if (erro != ESP_OK) {
            ESP_LOGE(TAG, "Erro ao instalar serviço de interrupção: %s\n", esp_err_to_name(erro));
        }
    gpio_isr_handler_add(SENSOR_INPUT_PIN, speed_conta_pulsos, NULL); // chama a rpm_conta_pulsos
}

float calcula_velocidade(float rpm) {
    float circunferencia = PI * DIAMETRO_RODA_METROS;
    float velocidade_kmh = (rpm * circunferencia * 60.0f) / 1000.0f;
    return velocidade_kmh;
}

void speed_rpm_task(void *pvParameter) {
    init_speed_gpio();
    ESP_LOGI(TAG, "RPM task iniciada\n");

    const float fator_rpm = 60.0f / N_DENTES;
    dataQueue speed_data;

    while (1) {
        uint32_t count;

        taskENTER_CRITICAL();
        count = pulsos;
        pulsos = 0;
        taskEXIT_CRITICAL();

        float rpm = count * fator_rpm;
        float velocidade = calcula_velocidade(rpm);

        speed_data.velocidade = velocidade;
        xQueueSend(fila_dados, &speed_data, portMAX_DELAY);

        ESP_LOGI(TAG, "Velocidade: %.2f km/h", velocidade);

        vTaskDelay(pdMS_TO_TICKS(500));
    }
}
