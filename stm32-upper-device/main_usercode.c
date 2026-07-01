/**
 * STM32 Perangkat Atas - Kontrol SR1-SR12 via RS485
 * Tempel kode ini ke bagian USER CODE yang sesuai di main.c STM32CubeIDE
 *
 * Pin:
 *   PA8       = DE/RE MAX485 (direction control)
 *   PA9/PA10  = USART1 TX/RX (otomatis dari CubeMX)
 *   PB0       = SR1   PB1  = SR2   PB2  = SR3
 *   PB5       = SR4   PB6  = SR5   PB7  = SR6
 *   PB8       = SR7   PB9  = SR8   PB10 = SR9
 *   PB11      = SR10  PB12 = SR11  PB13 = SR12
 */

/* ================================================================
   USER CODE BEGIN Includes
   ================================================================ */
#include <string.h>
#include <stdio.h>
#include <stdlib.h>
/* ================================================================
   USER CODE END Includes
   ================================================================ */


/* ================================================================
   USER CODE BEGIN PD  (Private Defines)
   ================================================================ */
#define RELAY_COUNT     12
#define RX_BUFFER_SIZE  32
#define PIN_ON          GPIO_PIN_RESET   /* Active LOW */
#define PIN_OFF         GPIO_PIN_SET
/* ================================================================
   USER CODE END PD
   ================================================================ */


/* ================================================================
   USER CODE BEGIN PV  (Private Variables)
   ================================================================ */
typedef struct {
    GPIO_TypeDef *port;
    uint16_t      pin;
} RelayPin_t;

static const RelayPin_t relays[RELAY_COUNT] = {
    {GPIOB, GPIO_PIN_0},   /* SR1  */
    {GPIOB, GPIO_PIN_1},   /* SR2  */
    {GPIOB, GPIO_PIN_2},   /* SR3  */
    {GPIOB, GPIO_PIN_5},   /* SR4  */
    {GPIOB, GPIO_PIN_6},   /* SR5  */
    {GPIOB, GPIO_PIN_7},   /* SR6  */
    {GPIOB, GPIO_PIN_8},   /* SR7  */
    {GPIOB, GPIO_PIN_9},   /* SR8  */
    {GPIOB, GPIO_PIN_10},  /* SR9  */
    {GPIOB, GPIO_PIN_11},  /* SR10 */
    {GPIOB, GPIO_PIN_12},  /* SR11 */
    {GPIOB, GPIO_PIN_13},  /* SR12 */
};

static uint8_t relay_state[RELAY_COUNT] = {0}; /* 0=OFF, 1=ON */

static uint8_t rx_byte;
static char    rx_buffer[RX_BUFFER_SIZE];
static uint8_t rx_index = 0;
/* ================================================================
   USER CODE END PV
   ================================================================ */


/* ================================================================
   USER CODE BEGIN 0  (Function Prototypes & Implementations)
   ================================================================ */

/* Set relay berdasarkan index (0-based) dan state (0=OFF, 1=ON) */
static void setRelay(uint8_t idx, uint8_t state)
{
    if (idx >= RELAY_COUNT) return;
    relay_state[idx] = state;
    HAL_GPIO_WritePin(relays[idx].port, relays[idx].pin,
                      state ? PIN_ON : PIN_OFF);
}

/* Kirim status semua SR ke perangkat bawah via RS485 */
static void sendStatus(void)
{
    char    tx_buf[200];
    uint8_t pos = 0;

    for (int i = 0; i < RELAY_COUNT; i++) {
        pos += sprintf(tx_buf + pos, "SR%d=%s", i + 1,
                       relay_state[i] ? "ON" : "OFF");
        if (i < RELAY_COUNT - 1) tx_buf[pos++] = ' ';
    }
    tx_buf[pos++] = '\r';
    tx_buf[pos++] = '\n';

    HAL_GPIO_WritePin(GPIOA, GPIO_PIN_8, GPIO_PIN_SET);   /* TX mode */
    HAL_UART_Transmit(&huart1, (uint8_t *)tx_buf, pos, 200);
    HAL_GPIO_WritePin(GPIOA, GPIO_PIN_8, GPIO_PIN_RESET); /* RX mode */
}

/* Parse perintah yang masuk, contoh: "SR1 ON" atau "SR12 OFF" */
static void parseCommand(char *cmd)
{
    /* Lewati spasi di depan */
    while (*cmd == ' ') cmd++;

    /* Harus diawali "SR" */
    if (strncmp(cmd, "SR", 2) != 0) return;

    char *p = cmd + 2;
    int   n = atoi(p);                     /* Nomor SR */
    if (n < 1 || n > RELAY_COUNT) return;

    /* Cari spasi pemisah */
    while (*p && *p != ' ') p++;
    if (*p == '\0') return;
    p++;                                   /* Lewati spasi */

    if (strcmp(p, "ON") == 0) {
        setRelay(n - 1, 1);
    } else if (strcmp(p, "OFF") == 0) {
        setRelay(n - 1, 0);
    } else if (strcmp(p, "STATUS") == 0) {
        /* Perintah STATUS: hanya minta balasan tanpa ubah relay */
    } else {
        return;
    }

    sendStatus();
}

/* Callback UART RX interrupt — dipanggil tiap 1 byte diterima */
void HAL_UART_RxCpltCallback(UART_HandleTypeDef *huart)
{
    if (huart->Instance != USART1) return;

    if (rx_byte == '\n') {
        /* Hapus \r jika ada */
        if (rx_index > 0 && rx_buffer[rx_index - 1] == '\r') rx_index--;

        rx_buffer[rx_index] = '\0';

        if (rx_index > 0) {
            parseCommand(rx_buffer);
        }
        rx_index = 0;

    } else if (rx_byte != '\r') {
        if (rx_index < RX_BUFFER_SIZE - 1) {
            rx_buffer[rx_index++] = rx_byte;
        } else {
            rx_index = 0; /* Buffer penuh, reset */
        }
    }

    /* Arm ulang interrupt untuk byte berikutnya */
    HAL_UART_Receive_IT(&huart1, &rx_byte, 1);
}
/* ================================================================
   USER CODE END 0
   ================================================================ */


/* ================================================================
   USER CODE BEGIN 2  (Setelah semua MX_xxx_Init(), dalam main())
   ================================================================ */
/*
    // Mulai dalam mode receive (DE/RE = LOW)
    HAL_GPIO_WritePin(GPIOA, GPIO_PIN_8, GPIO_PIN_RESET);

    // Semua relay OFF saat power-on
    for (int i = 0; i < RELAY_COUNT; i++) {
        HAL_GPIO_WritePin(relays[i].port, relays[i].pin, PIN_OFF);
    }

    // Mulai terima data via interrupt
    HAL_UART_Receive_IT(&huart1, &rx_byte, 1);
*/
/* ================================================================
   USER CODE END 2
   ================================================================ */


/* ================================================================
   USER CODE BEGIN WHILE  (Di dalam while(1) pada main())
   ================================================================ */
/*
    while (1) {
        HAL_IWDG_Refresh(&hiwdg);   // Refresh watchdog setiap loop

        // USER CODE END WHILE
        // USER CODE BEGIN 3
    }
*/
/* ================================================================
   USER CODE END WHILE / BEGIN 3
   ================================================================ */
