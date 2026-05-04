#include <Arduino.h>

static const uint8_t SENSOR_TRIGGER_PIN = 5;
static const uint8_t SENSOR_ECHO_PIN = 18;
static const uint8_t LED_PIN = 2;

static const TickType_t SENSOR_DELAY_TICKS = pdMS_TO_TICKS(200);
static const TickType_t LED_DELAY_TICKS = pdMS_TO_TICKS(500);

static void log_rtos_line(const char *task_name, const char *message)
{
    Serial.print("[RTOS][");
    Serial.print(task_name);
    Serial.print("][core ");
    Serial.print(xPortGetCoreID());
    Serial.print("][");
    Serial.print((unsigned long)millis());A
    Serial.print(" ms] ");
    Serial.println(message);
}

static void Task_Sensor(void *pvParameters)
{
    (void)pvParameters;

    for (;;) {
        digitalWrite(SENSOR_TRIGGER_PIN, LOW);
        delayMicroseconds(2);
        digitalWrite(SENSOR_TRIGGER_PIN, HIGH);
        delayMicroseconds(10);
        digitalWrite(SENSOR_TRIGGER_PIN, LOW);

        unsigned long duration = pulseIn(SENSOR_ECHO_PIN, HIGH, 30000UL);
        char log_buffer[96];
        if (duration == 0) {
            log_rtos_line("Task_Sensor", "Jarak timeout / tidak ada pantulan");
        } else {
            float distanceCm = (duration * 0.0343f) / 2.0f;
            snprintf(log_buffer, sizeof(log_buffer), "Jarak: %.2f cm", distanceCm);
            log_rtos_line("Task_Sensor", log_buffer);
        }

        vTaskDelay(SENSOR_DELAY_TICKS);
    }
}

static void Task_LED(void *pvParameters)
{
    (void)pvParameters;

    for (;;) {
        bool led_state = !digitalRead(LED_PIN);
        digitalWrite(LED_PIN, led_state);

        char log_buffer[48];
        snprintf(log_buffer, sizeof(log_buffer), "LED Pin %u = %s",
                 (unsigned int)LED_PIN,
                 led_state ? "ON" : "OFF");
        log_rtos_line("Task_LED", log_buffer);

        vTaskDelay(LED_DELAY_TICKS);
    }
}

void setup()
{
    Serial.begin(115200);
    delay(1000);

    pinMode(SENSOR_TRIGGER_PIN, OUTPUT);
    pinMode(SENSOR_ECHO_PIN, INPUT);
    pinMode(LED_PIN, OUTPUT);

    digitalWrite(SENSOR_TRIGGER_PIN, LOW);
    digitalWrite(LED_PIN, LOW);

    Serial.println("[RTOS] Task scheduler start");
    Serial.println("[RTOS] Task_Sensor: HC-SR04 trigger=5 echo=18 interval=200ms");
    Serial.println("[RTOS] Task_LED: LED pin=2 interval=500ms");

    BaseType_t sensorTaskCreated = xTaskCreate(
        Task_Sensor,
        "Task_Sensor",
        2048,
        NULL,
        2,
        NULL
    );

    BaseType_t ledTaskCreated = xTaskCreate(
        Task_LED,
        "Task_LED",
        1024,
        NULL,
        1,
        NULL
    );

    if (sensorTaskCreated != pdPASS || ledTaskCreated != pdPASS) {
        Serial.println("[RTOS] Gagal membuat salah satu task");
    } else {
        Serial.println("[RTOS] Task berhasil dibuat: Task_Sensor dan Task_LED");
    }
}

void loop()
{
    vTaskDelay(pdMS_TO_TICKS(1000));
}