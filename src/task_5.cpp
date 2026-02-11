/*
 * -----------------------------------------------------------------------------
 * --- FINAL VERSION: FAST 1-SECOND LOOP ---
 * -----------------------------------------------------------------------------
 */
#include "projects.h"
#include <Arduino.h>
#include <DHT20.h>
#include <Wire.h>
#include <Adafruit_NeoPixel.h> 
#include "dht_anomaly_model.h"
#include <TensorFlowLite_ESP32.h>
#include "tensorflow/lite/micro/all_ops_resolver.h"
#include "tensorflow/lite/micro/micro_error_reporter.h"
#include "tensorflow/lite/micro/micro_interpreter.h"
#include "tensorflow/lite/micro/system_setup.h"
#include "tensorflow/lite/schema/schema_generated.h"
#include "global.h"

// --- Hardware Pin Definitions (Yolo UNO) ---
#define PIN_NEOPIXEL    45   // Onboard RGB
#define PIN_GREEN_LED   48   // Onboard Green LED (Heartbeat)
#define NUM_PIXELS      1    

// --- Synchronization Objects ---
SemaphoreHandle_t sensorMutex; 
SemaphoreHandle_t printMutex;  
SemaphoreHandle_t i2cMutex;    

SemaphoreHandle_t dataReadySemaphore; 
QueueHandle_t ledResultQueue;         

// --- TFLite Globals ---
namespace {
    tflite::ErrorReporter *error_reporter = nullptr;
    const tflite::Model *model = nullptr;
    tflite::MicroInterpreter *interpreter = nullptr;
    TfLiteTensor *input = nullptr;
    TfLiteTensor *output = nullptr;
    constexpr int kTensorArenaSize = 32 * 1024; 
    alignas(16) uint8_t tensor_arena[kTensorArenaSize];
}

void setupTinyML() {
    static tflite::MicroErrorReporter micro_error_reporter;
    error_reporter = &micro_error_reporter;
    model = tflite::GetModel(dht_anomaly_model_tflite);
    static tflite::AllOpsResolver resolver;
    static tflite::MicroInterpreter static_interpreter(
        model, resolver, tensor_arena, kTensorArenaSize, error_reporter);
    interpreter = &static_interpreter;
    interpreter->AllocateTensors();
    input = interpreter->input(0);
    output = interpreter->output(0);
}

// --- LED Task (Visuals) ---
void TaskLEDControl(void *pvParameters) {
    pinMode(PIN_GREEN_LED, OUTPUT);
    Adafruit_NeoPixel pixels(NUM_PIXELS, PIN_NEOPIXEL, NEO_GRB + NEO_KHZ800);
    pixels.begin();
    pixels.setBrightness(30); 

    int currentSystemState = 0; // 0 = Normal, 1 = Anomaly
    bool redToggle = false;     // For blinking animation
    int incomingMessage = -1;

    while (1) {
        // Check for new data (Non-blocking check)
        if (xQueueReceive(ledResultQueue, &incomingMessage, 0) == pdTRUE) {
            
            // --- SYNC EVENT: GREEN HEARTBEAT ---
            digitalWrite(PIN_GREEN_LED, HIGH);
            vTaskDelay(50 / portTICK_PERIOD_MS); 
            digitalWrite(PIN_GREEN_LED, LOW);

            // Update state for NeoPixel
            currentSystemState = incomingMessage;
        }

        // --- CONTINUOUS VISUALS (NeoPixel) ---
        if (currentSystemState == 0) {
            // NORMAL: Constant Cyan
            pixels.setPixelColor(0, pixels.Color(0, 255, 255));
            pixels.show();
        } 
        else {
            // ANOMALY: Blink Red
            redToggle = !redToggle;
            if (redToggle) {
                pixels.setPixelColor(0, pixels.Color(255, 0, 0)); // RED
            } else {
                pixels.setPixelColor(0, pixels.Color(0, 0, 0));   // OFF
            }
            pixels.show();
        }

        // Animation Loop Speed
        vTaskDelay(250 / portTICK_PERIOD_MS);
    }
}

// --- Sensor Task ---
void TaskTemperature_Humidity(void *pvParameters) {
    DHT20 dht20;

    if (xSemaphoreTake(i2cMutex, portMAX_DELAY) == pdTRUE) {
        Wire.begin(GPIO_NUM_11, GPIO_NUM_12);
        dht20.begin();
        xSemaphoreGive(i2cMutex);
    }

    while (1) {
        // --- CHANGED: 1 SECOND DELAY ---
        vTaskDelay(1000 / portTICK_PERIOD_MS);

        if (xSemaphoreTake(i2cMutex, portMAX_DELAY) == pdTRUE) {
            dht20.read();
            
            if (xSemaphoreTake(sensorMutex, portMAX_DELAY) == pdTRUE) {
                glob_temperature = (float)dht20.getTemperature();
                glob_humidity = (float)dht20.getHumidity();
                xSemaphoreGive(sensorMutex);
            }
            xSemaphoreGive(i2cMutex);
            xSemaphoreGive(dataReadySemaphore); 
        }
    }
}

// --- ML & Print Task ---
void TaskTinyML(void *pvParameters) {
    const float ANOMALY_THRESHOLD = 0.5;
    char output_buffer[128]; 
    int ledCommand = 0;

    while (1) {
        if (xSemaphoreTake(dataReadySemaphore, portMAX_DELAY) == pdTRUE) {
            
            float current_temp = 0.0;
            float current_hum = 0.0;

            if (xSemaphoreTake(sensorMutex, portMAX_DELAY) == pdTRUE) {
                current_temp = glob_temperature;
                current_hum = glob_humidity;
                xSemaphoreGive(sensorMutex);
            }

            if (input != nullptr) {
                input->data.f[0] = current_temp;
                input->data.f[1] = current_hum;
                interpreter->Invoke();
            }
            
            float result = output->data.f[0];
            const char *category = (result > ANOMALY_THRESHOLD) ? "ANOMALY" : "Normal";
            
            // Set Command
            if (result > ANOMALY_THRESHOLD) {
                ledCommand = 1; 
            } else {
                ledCommand = 0; 
            }

            // --- 1. TRIGGER LED FIRST ---
            xQueueSend(ledResultQueue, &ledCommand, portMAX_DELAY);

            // --- 2. PREPARE & PRINT SERIAL ---
            snprintf(output_buffer, sizeof(output_buffer),
                     "Sensor Read: [Temp: %.2f *C, Humidity: %.2f %%] --- ML Result: %.2f -> CATEGORY: %s",
                     current_temp, current_hum, result, category);

            if (xSemaphoreTake(i2cMutex, portMAX_DELAY) == pdTRUE) {
                if (xSemaphoreTake(printMutex, portMAX_DELAY) == pdTRUE) {
                    Serial.println(output_buffer);
                    xSemaphoreGive(printMutex);
                }
                xSemaphoreGive(i2cMutex);
            }
        }
    }
}

void setup_task_5() {
    Serial.setTxBufferSize(1024); 
    Serial.begin(115200);
    Serial.println("--- Anomaly Detection: 1 Second Version ---");

    sensorMutex = xSemaphoreCreateMutex();
    printMutex = xSemaphoreCreateMutex();
    i2cMutex = xSemaphoreCreateMutex();
    
    dataReadySemaphore = xSemaphoreCreateBinary();
    ledResultQueue = xQueueCreate(1, sizeof(int));

    setupTinyML();

    xTaskCreate(TaskLEDControl, "LED", 2500, NULL, 1, NULL);

    xTaskCreatePinnedToCore(
        TaskTemperature_Humidity, 
        "Sensor", 
        4096, 
        NULL, 
        2, 
        NULL, 
        1 
    );

    xTaskCreatePinnedToCore(
        TaskTinyML, 
        "TinyML", 
        16384, 
        NULL, 
        2, 
        NULL, 
        1 
    );
    
    Serial.println("System initialized.");
}

void loop_task_5() { vTaskDelay(1000); }