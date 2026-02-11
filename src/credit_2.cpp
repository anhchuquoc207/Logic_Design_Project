#include "projects.h"
#include <Arduino.h>

// Pin declarations
const int BUTTON_PIN = 0;   // "BOOT" button on Yolo UNO board is GPIO0
const int LED_PIN = 48;     // New LED pin according to your request

// Global variable for Queue
QueueHandle_t buttonQueue;

//================================================================
// TASK 1: SENDER (Sends button signal)
// This task is exactly the same as before.
// Monitors the button; when pressed, sends number 1 to the queue.
//================================================================
void taskButtonSender(void *pvParameters) {
  Serial.println("Task Sender (Button) started.");
  int lastButtonState = HIGH; 

  for (;;) {
    int currentButtonState = digitalRead(BUTTON_PIN);

    // Check if button was just *pressed* (transition from HIGH to LOW)
    if (currentButtonState == LOW && lastButtonState == HIGH) {
      
      // Debounce
      vTaskDelay(50 / portTICK_PERIOD_MS);
      currentButtonState = digitalRead(BUTTON_PIN);

      if (currentButtonState == LOW) {
        Serial.println("Button press detected! Sending message...");
        
        int message = 1; // Send a simple message

        // Send message to queue
        if (xQueueSend(buttonQueue, &message, 0) == pdPASS) {
          Serial.println("-> Message sent successfully.");
        } else {
          Serial.println("-> ERROR: Queue is full!");
        }
        
        // Wait until the button is released
        while (digitalRead(BUTTON_PIN) == LOW) {
          vTaskDelay(10 / portTICK_PERIOD_MS);
        }
        Serial.println("Button released.");
      }
    }

    lastButtonState = currentButtonState;
    vTaskDelay(20 / portTICK_PERIOD_MS);
  }
}

//================================================================
// TASK 2: RECEIVER (Receives signal and toggles LED)
// This task has been updated according to your request.
// It waits for a message, and when received, toggles the LED state on
// GPIO 48 and prints "LED On" or "LED Off".
//================================================================
void taskLedReceiver(void *pvParameters) {
  Serial.println("Task Receiver (LED) started. Waiting for messages...");
  
  int receivedMessage; // Variable to store the message
  int ledState = LOW;  // Current state of LED, initially OFF

  // Configure LED pin as OUTPUT here (since this task owns it)
  pinMode(LED_PIN, OUTPUT);
  digitalWrite(LED_PIN, ledState); // Ensure LED is off at start

  for (;;) {
    // Wait indefinitely until a message arrives
    if (xQueueReceive(buttonQueue, &receivedMessage, portMAX_DELAY) == pdPASS) {
      
      // Message received!
      // Toggle the LED state
      ledState = !ledState;
      digitalWrite(LED_PIN, ledState);

      // Print the new state, just like in your code
      if (ledState == HIGH) {
        Serial.println("LED On");
      } else {
        Serial.println("LED Off");
      }
    }
  }
}

//================================================================
// SETUP FUNCTION
//================================================================
void setup_credit_2() {
  Serial.begin(115200);
  vTaskDelay(1000 / portTICK_PERIOD_MS); 
  Serial.println("Starting Button and Queue program (GPIO 48)");

  // Configure BUTTON pin
  pinMode(BUTTON_PIN, INPUT_PULLUP); // Use internal pull-up resistor

  // Initialize Queue
  buttonQueue = xQueueCreate(5, sizeof(int));

  if (buttonQueue == NULL) {
    Serial.println("ERROR: Cannot create queue!");
    while(1);
  }
  Serial.println("Queue created successfully.");

  // Initialize and run 2 tasks
  xTaskCreatePinnedToCore(
      taskButtonSender,   
      "ButtonSender",     
      2048,               
      NULL,               
      1,                  
      NULL,               
      1);                 

  xTaskCreatePinnedToCore(
      taskLedReceiver,    
      "LedReceiver",      
      2048,               
      NULL,               
      1,                  
      NULL,               
      1);                 

  Serial.println("Created 2 tasks. setup() complete.");
  // Delete setup() and loop() tasks to save resources
  vTaskDelete(NULL);
}

void loop_credit_2() {}