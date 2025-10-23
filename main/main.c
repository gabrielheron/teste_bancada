// Include padrão
#include <stdio.h>

// Include extern
#include "../include/common.h"
#include "../include/fila.h"
#include "../include/motor.h"
#include "../include/datastore.h"
#include "../include/speed.h"
#include "../include/capacitivo.h"

// Constante de depuração
#define TAG "main"

#define MOTOR_RPM_STACK_MEMORY 2048
#define MOTOR_RPM_PRIORITY 10
#define SPEED_RPM_STACK_MEMORY 2048
#define SPEED_RPM_PRIORITY 10
#define SHEETS_STACK_MEMORY 4096
#define SHEETS_STACK_PRIORITY 8
#define CAPACITIVO_STACK_MEMORY 512
#define CAPACITIVO_PRIORITY 1

#define CORE_0 0
#define CORE_1 1

QueueHandle_t fila_dados = NULL;

void app_main(void)
{
    ESP_LOGI(TAG, "Inicializando o sistema...");

    fila_dados = xQueueCreate(20, sizeof(dataQueue));
    if (fila_dados == NULL) {
        ESP_LOGE(TAG, "Erro ao criar fila de dados!");
        return;
    }

    if (xTaskCreatePinnedToCore(motor_rpm_init, "MOTOR_task", MOTOR_RPM_STACK_MEMORY, NULL, MOTOR_RPM_PRIORITY, NULL, CORE_1) != pdPASS) {
        ESP_LOGE(TAG, "Falha ao criar task MOTOR");
    }

    if (xTaskCreatePinnedToCore(send_data_sheets_task, "SHEETS_task", SHEETS_STACK_MEMORY, NULL, SHEETS_STACK_PRIORITY, NULL, CORE_0) != pdPASS) {
        ESP_LOGE(TAG, "Falha ao criar task SHEETS");
    }

    if (xTaskCreatePinnedToCore(speed_rpm_task, "SPEED-TASK", SPEED_RPM_STACK_MEMORY, NULL,     SPEED_RPM_PRIORITY, NULL, CORE_1) != pdPASS) {

        ESP_LOGE(TAG, "Falha ao criar task SPEED");
    }

    if (xTaskCreatePinnedToCore(led_task, "LED-TASK", CAPACITIVO_STACK_MEMORY, NULL, CAPACITIVO_PRIORITY, NULL, CORE_1) != pdPASS){

        ESP_LOGE(TAG, "Falha ao criar task LED");
    }

    ESP_LOGI(TAG, "Sistema inicializado com sucesso!");
}
