// =====================================================================
// Teste do driver TB6612 - liga os pinos de controle "na mao" e le de volta
// o nivel real de cada pino do ESP32.
//
// Comandos no monitor (digite e aperte Enter):
//   a        motor A para frente (STBY=1, PWMA=1, AIN1=1, AIN2=0)
//   b        motor B para frente (STBY=1, PWMB=1, BIN1=1, BIN2=0)
//   ab       os dois
//   0        tudo desligado
//   stby 1   liga/desliga um pino especifico (stby, pwma, ain1, ain2,
//            pwmb, bin1, bin2), com 0 ou 1
//   s        mostra o estado de todos os pinos
//   ?        ajuda
//
// Seguranca: 10 s depois do ultimo comando que liga algo, tudo desliga.
// =====================================================================
#include <stdbool.h>
#include <stdio.h>
#include <string.h>
#include <strings.h>

#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "driver/gpio.h"
#include "driver/uart.h"

#define DESLIGA_APOS_MS 10000

typedef struct {
    const char *nome;
    int gpio;
    int escrito;   // o que o ESP32 mandou
} pino_t;

// Mesmo mapa da montagem atual
static pino_t pinos[] = {
    { "STBY", 19, 0 },
    { "PWMA", 23, 0 },
    { "AIN1", 21, 0 },
    { "AIN2", 22, 0 },
    { "PWMB", 16, 0 },   // RX2
    { "BIN1", 18, 0 },
    { "BIN2", 17, 0 },   // TX2
};
#define N_PINOS ((int)(sizeof(pinos) / sizeof(pinos[0])))

static TickType_t ligado_em = 0;
static bool algo_ligado = false;

static void escrever(int i, int v)
{
    pinos[i].escrito = v ? 1 : 0;
    gpio_set_level(pinos[i].gpio, pinos[i].escrito);
}

static int achar(const char *nome)
{
    for (int i = 0; i < N_PINOS; i++) {
        if (strcasecmp(nome, pinos[i].nome) == 0) return i;
    }
    return -1;
}

static void atualizar_timer(void)
{
    algo_ligado = false;
    for (int i = 0; i < N_PINOS; i++) {
        if (pinos[i].escrito) algo_ligado = true;
    }
    ligado_em = xTaskGetTickCount();
}

static void tudo_desligado(void)
{
    for (int i = 0; i < N_PINOS; i++) escrever(i, 0);
    algo_ligado = false;
}

static void status(void)
{
    printf("\n  Pino  GPIO  Escrito  Lido  \n");
    printf("  ----  ----  -------  ----  \n");
    for (int i = 0; i < N_PINOS; i++) {
        int lido = gpio_get_level(pinos[i].gpio);   // nivel real no pino
        const char *aviso = (lido == pinos[i].escrito) ? "ok" : "<<< DIFERENTE";
        printf("  %-4s  %4d  %7d  %4d  %s\n",
               pinos[i].nome, pinos[i].gpio, pinos[i].escrito, lido, aviso);
    }
    if (algo_ligado) {
        int resta = DESLIGA_APOS_MS -
                    (int)((xTaskGetTickCount() - ligado_em) * portTICK_PERIOD_MS);
        printf("  (desliga sozinho em %d s)\n", resta > 0 ? resta / 1000 : 0);
    }
    printf("\n");
}

static void ajuda(void)
{
    printf("\nComandos: a | b | ab | 0 | <pino> <0|1> | s | ?\n");
    printf("Pinos: stby pwma ain1 ain2 pwmb bin1 bin2\n\n");
}

static void processar(char *l)
{
    char nome[8];
    int v;

    if (strcmp(l, "?") == 0) {
        ajuda();
        return;
    } else if (strcmp(l, "s") == 0) {
        // so mostra
    } else if (strcmp(l, "0") == 0) {
        tudo_desligado();
        printf("Tudo desligado.\n");
    } else if (strcasecmp(l, "a") == 0 || strcasecmp(l, "ab") == 0 ||
               strcasecmp(l, "b") == 0) {
        bool a = strchr(l, 'a') || strchr(l, 'A');
        bool b = strchr(l, 'b') || strchr(l, 'B');
        if (a) { escrever(achar("AIN2"), 0); escrever(achar("AIN1"), 1); escrever(achar("PWMA"), 1); }
        if (b) { escrever(achar("BIN2"), 0); escrever(achar("BIN1"), 1); escrever(achar("PWMB"), 1); }
        escrever(achar("STBY"), 1);
        atualizar_timer();
        printf("Motor %s ligado.\n", l);
    } else if (sscanf(l, "%7s %d", nome, &v) == 2 && achar(nome) >= 0) {
        escrever(achar(nome), v);
        atualizar_timer();
        printf("%s = %d\n", pinos[achar(nome)].nome, v ? 1 : 0);
    } else {
        printf("Comando desconhecido. Digite ? para ajuda.\n");
        return;
    }
    status();
}

void app_main(void)
{
    // INPUT_OUTPUT: o pino manda o sinal E permite ler o nivel real dele.
    // Se o ESP32 manda 1 e le 0, algo de fora esta puxando o pino para o GND.
    uint64_t mascara = 0;
    for (int i = 0; i < N_PINOS; i++) mascara |= (1ULL << pinos[i].gpio);
    gpio_config_t io = {
        .pin_bit_mask = mascara,
        .mode = GPIO_MODE_INPUT_OUTPUT,
        .pull_up_en = GPIO_PULLUP_DISABLE,
        .pull_down_en = GPIO_PULLDOWN_DISABLE,
        .intr_type = GPIO_INTR_DISABLE,
    };
    gpio_config(&io);
    tudo_desligado();

    uart_driver_install(UART_NUM_0, 256, 0, 0, NULL, 0);

    printf("\n=== Teste do driver TB6612 ===\n");
    ajuda();
    status();

    char linha[24];
    int n = 0;
    while (true) {
        uint8_t c;
        if (uart_read_bytes(UART_NUM_0, &c, 1, pdMS_TO_TICKS(50)) > 0) {
            if (c == '\r' || c == '\n') {
                if (n > 0) {
                    linha[n] = '\0';
                    printf("\n");
                    processar(linha);
                    n = 0;
                }
            } else if (c == 8 || c == 127) {
                if (n > 0) n--;
            } else if (n < (int)sizeof(linha) - 1) {
                linha[n++] = (char)c;
                uart_write_bytes(UART_NUM_0, (const char *)&c, 1);   // eco
            }
        }

        if (algo_ligado &&
            (xTaskGetTickCount() - ligado_em) * portTICK_PERIOD_MS >= DESLIGA_APOS_MS) {
            tudo_desligado();
            printf("\nTempo esgotado: tudo desligado.\n");
            status();
        }
    }
}
