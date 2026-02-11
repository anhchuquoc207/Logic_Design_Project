#include <Arduino.h>
#include <Adafruit_NeoPixel.h>
#include <semphr.h>
#include <Wire.h>     // NEW: Required for I2C
#include <DHT20.h>    // NEW: Sensor Library
#include "global.h"

// --- Definitions ---
#define NEO_PIN 45
#define LED_COUNT 1 

// --- Sensor Object ---
DHT20 dht20_task2; // Local sensor object for this task

// --- Externs ---
extern SemaphoreHandle_t xDataMutex;
extern float glob_humidity;

/**
 * @brief Helper function to blink NeoPixel
 */
void neo_fast_blink(Adafruit_NeoPixel &strip, uint32_t color, int blinks, int wait_ms) {
    for(int i = 0; i < blinks; i++) {
        strip.setPixelColor(0, color);
        strip.show();
        vTaskDelay(wait_ms / portTICK_PERIOD_MS);
        
        strip.setPixelColor(0, strip.Color(0, 0, 0)); // Turn off
        strip.show();
        vTaskDelay(wait_ms / portTICK_PERIOD_MS);
    }
}

// --- Main Task Implementation ---
void neo_blinky(void *pvParameters){

    Adafruit_NeoPixel strip(LED_COUNT, NEO_PIN, NEO_GRB + NEO_KHZ800);
    strip.begin();
    strip.clear();
    strip.show();

    float local_humi = 0.0; 

    while(1) {    
        // -------------------------------------------------
        // NEW: READ SENSOR DATA DIRECTLY
        // -------------------------------------------------
        dht20_task2.read();
        float current_reading = dht20_task2.getHumidity();

        // Update the global variable safely
        if (xSemaphoreTake(xDataMutex, portMAX_DELAY) == pdTRUE) {
            glob_humidity = current_reading; 
            xSemaphoreGive(xDataMutex);
        }
        // -------------------------------------------------
                      
        // 1. Read humidity from global (now updated above)
        if (xSemaphoreTake(xDataMutex, portMAX_DELAY) == pdTRUE) {
            local_humi = glob_humidity; 
            xSemaphoreGive(xDataMutex);
        }

        // 2. PRINT TO SERIAL (Added for debugging)
        Serial.print("Task 2 Monitor -> Humidity: ");
        Serial.print(local_humi);
        Serial.print(" %");

        // 3. Control LED based on humidity ranges
        if(local_humi == -99.0){
            Serial.println("  [State: ERROR - White Blink]");
            neo_fast_blink(strip, strip.Color(255, 255, 255), 1, 500); 
            vTaskDelay(1000 / portTICK_PERIOD_MS);
        } 
        else if (local_humi < 33.0){ // Dry
            Serial.println("  [State: DRY - Red Blink]");
            // Blink Red fast 3 times
            uint32_t red = strip.Color(255, 0, 0);
            neo_fast_blink(strip, red, 3, 100); 
            
            // Rest for 1 second (off)
            strip.clear();
            strip.show();
            vTaskDelay(1000 / portTICK_PERIOD_MS);

        } 
        else if (local_humi <= 66.0) { // Normal
            Serial.println("  [State: NORMAL - Solid Green]");
            // Solid Green
            strip.setPixelColor(0, strip.Color(0, 255, 0)); 
            strip.show();
            vTaskDelay(1000 / portTICK_PERIOD_MS); 

        } 
        else { // Wet
            Serial.println("  [State: WET - Solid Blue]");
            // Solid Blue
            strip.setPixelColor(0, strip.Color(0, 0, 255)); 
            strip.show();
            vTaskDelay(1000 / portTICK_PERIOD_MS);
        }
    }
}

void setup_task_2() {
    Serial.begin(115200);

    // 1. Initialize I2C and Sensor
    Wire.begin(11, 12);
    dht20_task2.begin();

    // 2. Initialize Mutex
    if (xDataMutex == NULL) {
        xDataMutex = xSemaphoreCreateMutex();
    }

    // 3. Create the Task
    xTaskCreatePinnedToCore(
        neo_blinky,   
        "NeoBlinky",  
        2048,         
        NULL,         
        1,            
        NULL,         
        1             
    );
    
    Serial.println("Task 2 started.");
    vTaskDelete(NULL); 
}

void loop_task_2() {
    // Empty loop
}