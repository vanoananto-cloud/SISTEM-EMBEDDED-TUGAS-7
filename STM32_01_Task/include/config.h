/**
 * ============================================================================
 * config.h - Konfigurasi Pin dan Parameter
 * STM32F103C8T6 Blue Pill + HC-SR04 + LED + USART1
 * ============================================================================
 */

#ifndef CONFIG_H
#define CONFIG_H

/* ========================== Konfigurasi LED ============================== */
/* LED Built-in pada Blue Pill (PC13, active LOW) */
#define LED_BUILTIN_PORT        GPIOC
#define LED_BUILTIN_PIN         GPIO_PIN_13
#define LED_BUILTIN_CLK_EN()    __HAL_RCC_GPIOC_CLK_ENABLE()

/* LED Eksternal 1 (PB0, active HIGH) */
#define LED_EXT1_PORT           GPIOB
#define LED_EXT1_PIN            GPIO_PIN_0
#define LED_EXT1_CLK_EN()       __HAL_RCC_GPIOB_CLK_ENABLE()

/* LED Eksternal 2 (PB1, active HIGH) */
#define LED_EXT2_PORT           GPIOB
#define LED_EXT2_PIN            GPIO_PIN_1
#define LED_EXT2_CLK_EN()       __HAL_RCC_GPIOB_CLK_ENABLE()

/* ======================== Konfigurasi Sensor HC-SR04 ===================== */
/* Trigger: PA0, Echo: PA1 */
#define HCSR04_TRIG_PORT        GPIOA
#define HCSR04_TRIG_PIN         GPIO_PIN_0
#define HCSR04_ECHO_PORT        GPIOA
#define HCSR04_ECHO_PIN         GPIO_PIN_1
#define HCSR04_CLK_EN()         __HAL_RCC_GPIOA_CLK_ENABLE()

/* ========================== Konfigurasi UART ============================= */
/* USART1: PA9 (TX), PA10 (RX) */
#define UART_INSTANCE           USART1
#define UART_BAUDRATE           115200
#define UART_TX_PORT            GPIOA
#define UART_TX_PIN             GPIO_PIN_9
#define UART_RX_PORT            GPIOA
#define UART_RX_PIN             GPIO_PIN_10
#define UART_CLK_EN()           __HAL_RCC_USART1_CLK_ENABLE()
#define UART_GPIO_CLK_EN()      __HAL_RCC_GPIOA_CLK_ENABLE()

/* ======================== Konfigurasi Task FreeRTOS ====================== */
/* Task Sensor HC-SR04 */
#define TASK_SENSOR_NAME        "Task_Sensor"
#define TASK_SENSOR_STACK_SIZE  384
#define TASK_SENSOR_PRIORITY    (tskIDLE_PRIORITY + 2)
#define TASK_SENSOR_PERIOD_MS   200

/* Task LED PC13 */
#define TASK_LED_NAME           "Task_LED"
#define TASK_LED_STACK_SIZE     256
#define TASK_LED_PRIORITY       (tskIDLE_PRIORITY + 1)
#define TASK_LED_PERIOD_MS      500

/* ======================= Konfigurasi Sistem ============================== */
#define SYSTEM_CLOCK_MHZ        72
#define PRINT_BUFFER_SIZE       256
#define MAX_TASK_COUNT          10

/* ======================== Macro Utility ================================== */
#define LED_ON(port, pin)       HAL_GPIO_WritePin(port, pin, GPIO_PIN_RESET)
#define LED_OFF(port, pin)      HAL_GPIO_WritePin(port, pin, GPIO_PIN_SET)
#define LED_TOGGLE(port, pin)   HAL_GPIO_TogglePin(port, pin)

/* Untuk LED built-in (active LOW) */
#define LED_BUILTIN_ON()        HAL_GPIO_WritePin(LED_BUILTIN_PORT, LED_BUILTIN_PIN, GPIO_PIN_RESET)
#define LED_BUILTIN_OFF()       HAL_GPIO_WritePin(LED_BUILTIN_PORT, LED_BUILTIN_PIN, GPIO_PIN_SET)
#define LED_BUILTIN_TOGGLE()    HAL_GPIO_TogglePin(LED_BUILTIN_PORT, LED_BUILTIN_PIN)

#define HCSR04_TRIG_HIGH()      HAL_GPIO_WritePin(HCSR04_TRIG_PORT, HCSR04_TRIG_PIN, GPIO_PIN_SET)
#define HCSR04_TRIG_LOW()       HAL_GPIO_WritePin(HCSR04_TRIG_PORT, HCSR04_TRIG_PIN, GPIO_PIN_RESET)
#define HCSR04_ECHO_READ()      HAL_GPIO_ReadPin(HCSR04_ECHO_PORT, HCSR04_ECHO_PIN)

#endif /* CONFIG_H */
