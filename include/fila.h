#ifndef FILA_H
#define FILA_H

#define TAM 6

#include "common.h"

typedef struct {

    float rpm_motor;
    float velocidade;
    char capacitivo[TAM];

} dataQueue;

extern QueueHandle_t fila_dados;

#endif