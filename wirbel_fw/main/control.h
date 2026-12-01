#pragma once
#include <stdbool.h>
#include <stdint.h>
#include "act.h"
#include "protocol.h"

typedef struct {
    estado_t estado;
    uint8_t  throttle;   // o que o carro aplica (nao o que o PC pediu)
    int8_t   steer;
    uint8_t  brake;
    uint8_t  drs_pct;
    uint16_t vbat_mv;
    uint16_t seq_eco;
    bool     re;         // andando de re
    bool     trocando;   // esperando o motor parar para trocar o sentido
    bool     calibrando;
} control_snapshot_t;

void control_init(void);
bool control_novo_comando(const cmd_pacote_t *c);   // true se aceito
void control_snapshot(control_snapshot_t *out);
const char *control_nome_estado(estado_t e);

// ---- Modo de calibracao (usado pelo console serial) ----
void control_calib(bool ativo);
void control_calib_servo(servo_t s, int us);
// motor 0 = A, 1 = B; pct de -100 a 100 (negativo = re); roda 2 s e para
void control_calib_motor(int motor, int pct);
