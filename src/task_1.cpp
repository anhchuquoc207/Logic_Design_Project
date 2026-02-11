#include <Arduino.h>
#include <semphr.h>
#include <Wire.h>     // NEW: Required for I2C
#include <DHT20.h>    // NEW: Sensor Library
#include "global.h"

// --- Definitions ---
#define LED_GPIO 48

// --- Sensor Object ---
DHT20 dht20_task1; // Create a local DHT20 object for this task

// --- Externs ---
extern SemaphoreHandle_t xDataMutex;
extern float glob_temperature;

// --- Task Implementation ---
void led_blinky(void *pvParameters){
  pinMode(LED_GPIO, OUTPUT);
  
  // Local variables
  uint32_t on_delay_ms = 1000;
  uint32_t off_delay_ms = 1000;
  float local_temp = 0.0; 
  
  while(1) {
    // -------------------------------------------------
    // NEW: READ SENSOR DATA DIRECTLY
    // -------------------------------------------------
    dht20_task1.read();
    float current_reading = dht20_task1.getTemperature();

    // Update the global variable safely
    if (xSemaphoreTake(xDataMutex, portMAX_DELAY) == pdTRUE) {
        glob_temperature = current_reading; 
        xSemaphoreGive(xDataMutex);
    }
    // -------------------------------------------------

    // 1. Read temperature (Now it has the real value from above)
    if (xSemaphoreTake(xDataMutex, portMAX_DELAY) == pdTRUE) {
        local_temp = glob_temperature; 
        xSemaphoreGive(xDataMutex);
    }

    // 2. PRINT TO SERIAL (Added as requested)
    Serial.print("Task 1 Monitor -> Temp: ");
    Serial.print(local_temp);
    Serial.println(" *C");

    // 3. Determine blink speed based on temperature
    if (local_temp == -99.0){ // Error
      Serial.println("   [State: ERROR]");
      on_delay_ms = 500;
      off_delay_ms = 500;
    } else if (local_temp < 22.0){ // Cold
      Serial.println("   [State: COLD]");
      on_delay_ms = 2000;
      off_delay_ms = 4000;
    } else if (local_temp >= 22.0 && local_temp < 30.0){ // Normal
      Serial.println("   [State: NORMAL]");
      on_delay_ms = 2000;
      off_delay_ms = 2000;
    } else { // Hot
      Serial.println("   [State: HOT]");
      on_delay_ms = 1000;
      off_delay_ms = 1000;
    }

    // 4. Blink LED
    digitalWrite(LED_GPIO, HIGH);   
    vTaskDelay(on_delay_ms / portTICK_PERIOD_MS); 
    digitalWrite(LED_GPIO, LOW);    
    vTaskDelay(off_delay_ms / portTICK_PERIOD_MS);      
  }
}

void setup_task_1() {
    Serial.begin(115200);

    // 1. Initialize I2C and Sensor (Same pins as Yolo UNO)
    Wire.begin(11, 12); 
    dht20_task1.begin();

    // 2. Initialize Mutex
    if (xDataMutex == NULL) {
        xDataMutex = xSemaphoreCreateMutex();
    }

    // 3. Create the Task
    xTaskCreatePinnedToCore(
        led_blinky,   
        "LedBlinky",  
        2048,         
        NULL,         
        1,            
        NULL,         
        1             
    );
    
    Serial.println("Task 1 started.");
    vTaskDelete(NULL); 
}

void loop_task_1() {
    // Empty loop
}