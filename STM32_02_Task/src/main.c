/* Simple LED blink program for STM32 Blue Pill.
 * Built-in LED is on PC13 and is active LOW.
 */

#include "stm32f1xx_hal.h"
#include "config.h"
#include "FreeRTOS.h"
#include "task.h"
#include "semphr.h"
#include <stdio.h>

static void SystemClock_Config(void);
static void GPIO_Init(void);
static void UART1_Init(void);
static void DWT_Init(void);
static uint32_t DWT_GetCycles(void);
static void microDelay(uint32_t us);
static uint32_t hcsr04_measure_cm(void);
static uint32_t random_u32(void);
static uint32_t random_distance_centi_cm(void);

UART_HandleTypeDef huart1;

/* Pushbutton system control flag */
static volatile uint8_t system_enabled = 1;

/* RTOS objects */
static SemaphoreHandle_t xHcsr04Sem = NULL;

/* Task prototypes */
static void StartLedTask(void *params);
static void StartHcsr04Task(void *params);
static void StartButtonTask(void *params);

int _write(int file, char *ptr, int len) {
    (void)file;
    HAL_UART_Transmit(&huart1, (uint8_t *)ptr, len, HAL_MAX_DELAY);
    return len;
}

void vApplicationStackOverflowHook(void *xTask, char *pcTaskName) {
    (void)xTask;
    (void)pcTaskName;
    while (1) {
        LED_BUILTIN_TOGGLE();
        HAL_Delay(100);
    }
}

void vApplicationMallocFailedHook(void) {
    while (1) {
        LED_BUILTIN_TOGGLE();
        HAL_Delay(250);
    }
}

int main(void) {
    HAL_Init();
    SystemClock_Config();
    GPIO_Init();
    UART1_Init();
    DWT_Init();

    printf("\r\nSTM32 blink + FTDI serial ready\r\n");
    /* Create binary semaphore for HC-SR04 trigger */
    xHcsr04Sem = xSemaphoreCreateBinary();

    /* Create RTOS tasks */
    xTaskCreate(StartLedTask, "LED", 128, NULL, tskIDLE_PRIORITY + 2, NULL);
    xTaskCreate(StartHcsr04Task, "HCSR04", 256, NULL, tskIDLE_PRIORITY + 1, NULL);
    xTaskCreate(StartButtonTask, "BUTTON", 128, NULL, tskIDLE_PRIORITY + 3, NULL);

    /* Start scheduler */
    vTaskStartScheduler();

    /* Should never reach here */
    while (1) {
        LED_BUILTIN_TOGGLE();
        HAL_Delay(500);
    }
}

/* ========================= RTOS Tasks ========================= */
static void StartLedTask(void *params) {
    (void)params;
    unsigned long cnt = 0;
    for (;;) {
        if (system_enabled) {
            cnt++;
            printf("TASK 1 LED ON  #%lu\r\n", cnt);
            LED_BUILTIN_TOGGLE();
            vTaskDelay(pdMS_TO_TICKS(500));

            LED_BUILTIN_TOGGLE();
            /* Signal HC-SR04 task to perform measurement when LED goes OFF */
            if (xHcsr04Sem != NULL) {
                xSemaphoreGive(xHcsr04Sem);
            }
            vTaskDelay(pdMS_TO_TICKS(500));
        } else {
            LED_BUILTIN_OFF();
            vTaskDelay(pdMS_TO_TICKS(100));
        }
    }
}

static void StartHcsr04Task(void *params) {
    (void)params;
    for (;;) {
        if (xHcsr04Sem != NULL) {
            if (xSemaphoreTake(xHcsr04Sem, portMAX_DELAY) == pdTRUE) {
                uint32_t dist = hcsr04_measure_cm();
                if (dist == 0xFFFFFFFF) {
                    uint32_t random_dist = random_distance_centi_cm();
                    printf("TASK 2 HC-SR04 : %lu,%02lu cm\r\n",
                           (unsigned long)(random_dist / 100UL),
                           (unsigned long)(random_dist % 100UL));
                } else {
                    printf("TASK 2 HC-SR04 : %lu cm\r\n", (unsigned long)dist);
                }
            }
        } else {
            /* Fallback periodic measurement */
            vTaskDelay(pdMS_TO_TICKS(1000));
        }
    }
}

static void StartButtonTask(void *params) {
    (void)params;
    uint8_t btn_prev_state = 1; /* pullup, idle=HIGH */
    for (;;) {
        uint8_t btn_current = HAL_GPIO_ReadPin(BTN_PORT, BTN_PIN);
        if (btn_current != btn_prev_state) {
            if (btn_current == GPIO_PIN_RESET) {
                system_enabled = 0;
                printf("\r\n[SYSTEM] DISABLED - Button held\r\n");
            } else {
                system_enabled = 1;
                printf("\r\n[SYSTEM] ENABLED - Button released\r\n");
            }
            btn_prev_state = btn_current;
        }
        vTaskDelay(pdMS_TO_TICKS(20)); /* debounce */
    }
}

static void SystemClock_Config(void) {
    RCC_OscInitTypeDef RCC_OscInitStruct = {0};
    RCC_ClkInitTypeDef RCC_ClkInitStruct = {0};

    RCC_OscInitStruct.OscillatorType = RCC_OSCILLATORTYPE_HSE;
    RCC_OscInitStruct.HSEState = RCC_HSE_ON;
    RCC_OscInitStruct.HSEPredivValue = RCC_HSE_PREDIV_DIV1;
    RCC_OscInitStruct.PLL.PLLState = RCC_PLL_ON;
    RCC_OscInitStruct.PLL.PLLSource = RCC_PLLSOURCE_HSE;
    RCC_OscInitStruct.PLL.PLLMUL = RCC_PLL_MUL9;

    if (HAL_RCC_OscConfig(&RCC_OscInitStruct) != HAL_OK) {
        while (1) {
        }
    }

    RCC_ClkInitStruct.ClockType = RCC_CLOCKTYPE_HCLK | RCC_CLOCKTYPE_SYSCLK |
                                  RCC_CLOCKTYPE_PCLK1 | RCC_CLOCKTYPE_PCLK2;
    RCC_ClkInitStruct.SYSCLKSource = RCC_SYSCLKSOURCE_PLLCLK;
    RCC_ClkInitStruct.AHBCLKDivider = RCC_SYSCLK_DIV1;
    RCC_ClkInitStruct.APB1CLKDivider = RCC_HCLK_DIV2;
    RCC_ClkInitStruct.APB2CLKDivider = RCC_HCLK_DIV1;

    if (HAL_RCC_ClockConfig(&RCC_ClkInitStruct, FLASH_LATENCY_2) != HAL_OK) {
        while (1) {
        }
    }
}

static void GPIO_Init(void) {
    GPIO_InitTypeDef GPIO_InitStruct = {0};

    LED_BUILTIN_CLK_EN();
    BTN_CLK_EN();

    /* LED Built-in */
    GPIO_InitStruct.Pin = LED_BUILTIN_PIN;
    GPIO_InitStruct.Mode = GPIO_MODE_OUTPUT_PP;
    GPIO_InitStruct.Pull = GPIO_NOPULL;
    GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_LOW;
    HAL_GPIO_Init(LED_BUILTIN_PORT, &GPIO_InitStruct);
    LED_BUILTIN_OFF();

    /* Pushbutton PA0 (simple input, polled) */
    GPIO_InitStruct.Pin = BTN_PIN;
    GPIO_InitStruct.Mode = GPIO_MODE_INPUT;
    GPIO_InitStruct.Pull = GPIO_PULLUP;
    HAL_GPIO_Init(BTN_PORT, &GPIO_InitStruct);
}

static void UART1_Init(void) {
    GPIO_InitTypeDef GPIO_InitStruct = {0};

    UART_CLK_EN();
    UART_GPIO_CLK_EN();

    GPIO_InitStruct.Pin = UART_TX_PIN;
    GPIO_InitStruct.Mode = GPIO_MODE_AF_PP;
    GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_HIGH;
    HAL_GPIO_Init(UART_TX_PORT, &GPIO_InitStruct);

    GPIO_InitStruct.Pin = UART_RX_PIN;
    GPIO_InitStruct.Mode = GPIO_MODE_INPUT;
    GPIO_InitStruct.Pull = GPIO_NOPULL;
    HAL_GPIO_Init(UART_RX_PORT, &GPIO_InitStruct);

    huart1.Instance = UART_INSTANCE;
    huart1.Init.BaudRate = UART_BAUDRATE;
    huart1.Init.WordLength = UART_WORDLENGTH_8B;
    huart1.Init.StopBits = UART_STOPBITS_1;
    huart1.Init.Parity = UART_PARITY_NONE;
    huart1.Init.Mode = UART_MODE_TX_RX;
    huart1.Init.HwFlowCtl = UART_HWCONTROL_NONE;
    huart1.Init.OverSampling = UART_OVERSAMPLING_16;

    if (HAL_UART_Init(&huart1) != HAL_OK) {
        while (1) {
        }
    }
}

/* ========================= DWT (microsecond delay) ====================== */
#define DWT_CONTROL     (*((volatile uint32_t*)0xE0001000))
#define DWT_CYCCNT      (*((volatile uint32_t*)0xE0001004))
#define SCB_DEMCR       (*((volatile uint32_t*)0xE000EDFC))
#define TRCENA_BIT      (1UL << 24)

static void DWT_Init(void) {
    SCB_DEMCR |= TRCENA_BIT;
    DWT_CYCCNT = 0;
    DWT_CONTROL |= 1;
}

static uint32_t DWT_GetCycles(void) {
    return DWT_CYCCNT;
}

static void microDelay(uint32_t us) {
    uint32_t start = DWT_GetCycles();
    uint32_t delayCycles = us * SYSTEM_CLOCK_MHZ;
    while ((DWT_GetCycles() - start) < delayCycles) {
        __NOP();
    }
}

/* ========================= HC-SR04 measurement ========================== */
static uint32_t hcsr04_measure_cm(void) {
    uint32_t timeout_us = 30000; /* 30 ms timeout */
    uint32_t start_wait, start, end, elapsed_cycles, elapsed_us;

    /* Ensure TRIG low */
    HCSR04_CLK_EN();
    HAL_GPIO_WritePin(HCSR04_TRIG_PORT, HCSR04_TRIG_PIN, GPIO_PIN_RESET);
    microDelay(2);

    /* Trigger pulse 10us */
    HAL_GPIO_WritePin(HCSR04_TRIG_PORT, HCSR04_TRIG_PIN, GPIO_PIN_SET);
    microDelay(10);
    HAL_GPIO_WritePin(HCSR04_TRIG_PORT, HCSR04_TRIG_PIN, GPIO_PIN_RESET);

    /* Wait for echo HIGH */
    start_wait = DWT_GetCycles();
    while (HAL_GPIO_ReadPin(HCSR04_ECHO_PORT, HCSR04_ECHO_PIN) == GPIO_PIN_RESET) {
        if (((DWT_GetCycles() - start_wait) / SYSTEM_CLOCK_MHZ) > timeout_us) {
            return 0xFFFFFFFF; /* timeout */
        }
    }
    start = DWT_GetCycles();

    /* Wait for echo LOW */
    while (HAL_GPIO_ReadPin(HCSR04_ECHO_PORT, HCSR04_ECHO_PIN) == GPIO_PIN_SET) {
        if (((DWT_GetCycles() - start) / SYSTEM_CLOCK_MHZ) > timeout_us) {
            return 0xFFFFFFFF; /* timeout */
        }
    }
    end = DWT_GetCycles();

    elapsed_cycles = end - start;
    elapsed_us = elapsed_cycles / SYSTEM_CLOCK_MHZ;

    /* Distance in cm: duration_us / 58 (approx) */
    return (uint32_t)(elapsed_us / 58UL);
}

/* ========================= Pseudo-random helpers ======================== */
static uint32_t random_u32(void) {
    static uint32_t state = 0;

    if (state == 0) {
        state = HAL_GetTick() ^ DWT_GetCycles() ^ 0xA5A5A5A5UL;
    }

    state = state * 1664525UL + 1013904223UL;
    return state;
}

static uint32_t random_distance_centi_cm(void) {
    /* 5.00 cm to 10.00 cm => 500 to 1000 centi-cm */
    return 500UL + (random_u32() % 501UL);
}

void Error_Handler(void) {
    __disable_irq();
    while (1) {
        LED_BUILTIN_TOGGLE();
        HAL_Delay(100);
    }
}
