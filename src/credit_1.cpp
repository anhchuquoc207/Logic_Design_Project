#include <Arduino.h>
#include <Adafruit_NeoPixel.h>
#include "projects.h"
#include "global.h" // Access the global 'strip' object

// Define LED Pin (Green LED on Yolo UNO)
#ifndef LED_GPIO
#define LED_GPIO 48
#endif

// --- TASK 1: Slow Blinky (Green LED) ---
// This task runs independently. It blinks the LED every 1000ms.
void TaskBlink1(void *pvParameters) {
  Serial.println("Task 1 (Green LED) Started");
  pinMode(LED_GPIO, OUTPUT);

  for (;;) { // Infinite loop (like void loop)
    digitalWrite(LED_GPIO, HIGH);   // Turn ON
    // vTaskDelay is non-blocking! Other tasks run while this waits.
    vTaskDelay(1000 / portTICK_PERIOD_MS); 
    
    digitalWrite(LED_GPIO, LOW);    // Turn OFF
    vTaskDelay(1000 / portTICK_PERIOD_MS);
  }
}

// --- TASK 2: Fast Blinky (NeoPixel Cyan) ---
// This task runs faster (500ms). It proves that tasks don't block each other.
void TaskBlink2(void *pvParameters) {
  Serial.println("Task 2 (NeoPixel) Started");
  
  // We use the global 'strip' object from global.h
  strip.begin();
  strip.setBrightness(20); // Low brightness

  bool ledState = false;

  for (;;) {
    ledState = !ledState;

    if (ledState) {
      strip.setPixelColor(0, strip.Color(0, 255, 255)); // CYAN
    } else {
      strip.setPixelColor(0, strip.Color(0, 0, 0));   // OFF
    }
    strip.show();

    // Blink faster: every 300ms
    vTaskDelay(300 / portTICK_PERIOD_MS);
  }
}

// --- SETUP FUNCTION ---
void setup_credit_1() {
  Serial.begin(115200);
  Serial.println("--- CREDIT 1: Multi-Tasking (FreeRTOS Basics) ---");

  // Create Task 1 (Green LED)
  xTaskCreatePinnedToCore(
      TaskBlink1,   // Function to call
      "Task1",      // Name for debugging
      2048,         // Stack size (bytes)
      NULL,         // Parameter to pass
      1,            // Priority (1 is standard)
      NULL,         // Task handle
      1             // Core ID (0 or 1)
  );

  // Create Task 2 (NeoPixel)
  xTaskCreatePinnedToCore(
      TaskBlink2,   
      "Task2",      
      2048,               
      NULL,               
      1,                  
      NULL,               
      1
  );

  Serial.println("Tasks created. The scheduler takes over now.");
  
  // Delete the "setup" task since we don't need it anymore
  vTaskDelete(NULL);
}

// --- LOOP FUNCTION ---
void loop_credit_1() {
  // Empty! In FreeRTOS, we don't use the main loop. 
  // The tasks above run on their own.
}