// Include padrão 
#include <stdio.h>
#include "../include/common.h"
#include "../include/fila.h"
#include "../include/capacitivo.h"

// Include GPIO
#include "driver/gpio.h"

// Pinos das chaves
#define CHAVE_PIN1 GPIO_NUM_12
#define CHAVE_PIN2 GPIO_NUM_13

// Pinos do LED RGB
#define LED_RED_PIN   GPIO_NUM_26
#define LED_GREEN_PIN GPIO_NUM_25
#define LED_BLUE_PIN  GPIO_NUM_27

static const char* TAG = "fuel_level";

// Inicializa os GPIOs
static void init_gpio() {
    esp_rom_gpio_pad_select_gpio(CHAVE_PIN1);
    gpio_set_direction(CHAVE_PIN1, GPIO_MODE_INPUT);
    esp_rom_gpio_pad_select_gpio(CHAVE_PIN2);
    gpio_set_direction(CHAVE_PIN2, GPIO_MODE_INPUT);

    esp_rom_gpio_pad_select_gpio(LED_RED_PIN);
    gpio_set_direction(LED_RED_PIN, GPIO_MODE_OUTPUT);
    esp_rom_gpio_pad_select_gpio(LED_GREEN_PIN);
    gpio_set_direction(LED_GREEN_PIN, GPIO_MODE_OUTPUT);
    esp_rom_gpio_pad_select_gpio(LED_BLUE_PIN);
    gpio_set_direction(LED_BLUE_PIN, GPIO_MODE_OUTPUT);
}

// Lê os níveis das chaves
static int ler_chaves() {
    int chave1 = gpio_get_level(CHAVE_PIN1);
    int chave2 = gpio_get_level(CHAVE_PIN2);

    if (chave1 == 1 && chave2 == 1) return 3;
    if (chave1 == 0 && chave2 == 1) return 2;
    if (chave1 == 0 && chave2 == 0) return 1;
    if (chave1 == 1 && chave2 == 0) return 4;

    return 0;
}

// Controla o LED RGB
static void set_led_rgb(int r, int g, int b) {
    gpio_set_level(LED_RED_PIN, r);
    gpio_set_level(LED_GREEN_PIN, g);
    gpio_set_level(LED_BLUE_PIN, b);
}

// Task principal
void led_task(void *arg) {
    init_gpio();

    dataQueue capacitivo_state;

    while (1) {
        int nivel = ler_chaves();
        ESP_LOGI(TAG, "Nível de gasolina: %d", nivel);

        switch (nivel) {
            case 3: // Cheio
                set_led_rgb(0, 1, 0);
                capacitivo_state.capacitivo[TAM] = "CHEIO";
                break;
            case 2: // Médio
                set_led_rgb(1, 1, 0);
                capacitivo_state.capacitivo[TAM] = "MEDIO";
                break;
            case 1: // Baixo
                set_led_rgb(1, 0, 0);
                capacitivo_state.capacitivo[TAM] = "BAIXO";
                break;
            case 4: // Erro
                for (int i = 0; i < 5; i++) {
                    set_led_rgb(0, 0, 1);
                    vTaskDelay(pdMS_TO_TICKS(250));
                    set_led_rgb(0, 0, 0);
                    vTaskDelay(pdMS_TO_TICKS(250));
                }
                capacitivo_state.capacitivo[TAM] = "ERRO";
                break;
            default:
                set_led_rgb(0, 0, 0);
                ESP_LOGW(TAG, "Estado inválido");
        }

        vTaskDelay(pdMS_TO_TICKS(100000));
    }
}