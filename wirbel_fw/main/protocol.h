#pragma once
#include <stdint.h>

#define MAGIC_CMD 0xA5
#define MAGIC_TEL 0x5A

// ---- Bits do campo "flags" do comando ----
#define CMD_FLAG_RE        0x01   // botao A apertado: re

// ---- Bits do campo "flags" da telemetria ----
#define TEL_FLAG_RE        0x01   // o carro esta em re
#define TEL_FLAG_TROCANDO  0x02   // esperando o motor parar para trocar o sentido

// Comando PC -> carro (7 bytes, mesma ordem do struct.pack "<BHBbBB")
typedef struct __attribute__((packed)) {
    uint8_t  magic;
    uint16_t seq;
    uint8_t  throttle;   // 0..100
    int8_t   steer;      // -100..100
    uint8_t  brake;      // 0..100
    uint8_t  flags;      // CMD_FLAG_*
} cmd_pacote_t;

_Static_assert(sizeof(cmd_pacote_t) == 7, "cmd_pacote_t deve ter 7 bytes");

typedef enum {
    ESTADO_SEM_LINK  = 0,
    ESTADO_DESARMADO = 1,
    ESTADO_ARMADO    = 2,
    ESTADO_BAT_BAIXA = 3,
    ESTADO_CORTE     = 4,
} estado_t;

// Telemetria carro -> PC (11 bytes, mesma ordem do struct.pack "<BHBHBbBBB")
typedef struct __attribute__((packed)) {
    uint8_t  magic;
    uint16_t seq_eco;
    uint8_t  estado;
    uint16_t vbat_mv;
    uint8_t  throttle;
    int8_t   steer;
    uint8_t  brake;
    uint8_t  rx_por_s;
    uint8_t  flags;      // TEL_FLAG_*
} tel_pacote_t;

_Static_assert(sizeof(tel_pacote_t) == 11, "tel_pacote_t deve ter 11 bytes");
