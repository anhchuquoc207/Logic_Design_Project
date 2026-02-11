#include <Arduino.h>
#include "projects.h"
#include "global.h"

// Include all the friend's headers
#include "task_wifi.h"
#include "task_check_info.h"
#include "task_webserver.h"
#include "task_toogle_boot.h"
#include "temp_humi_monitor.h"

// --- Network Manager Task (Local to this project) ---
void network_manager_task(void *pvParameters)
{
  Serial.println("[Network Task] Starting...");
  bool hasConfig = check_info_File(false);
  
  if (hasConfig)
  {
    Serial.println("[Network Task] Config found. Connecting STA...");
    startSTA();
    Serial.print("[Network Task] IP: ");
    Serial.println(WiFi.localIP());
    isWifiConnected = true;
    xSemaphoreGive(xBinarySemaphoreInternet);
  }
  else
  {
    Serial.println("[Network Task] No config. Starting AP Mode.");
    startAP(); // Start AP so user can configure
    isWifiConnected = false;
    xSemaphoreGive(xBinarySemaphoreInternet); 
  }
  vTaskDelete(NULL);
}

// --- SETUP FUNCTION FOR PROJECT 3 & 4 ---
void setup_task_3_4() {
    Serial.begin(115200);
    Serial.println("--- RUNNING PROJECT: WEBSERVER & IOT ---");

    // 1. Init Semaphores
    if (g_sensorMutex == NULL) g_sensorMutex = xSemaphoreCreateMutex();
    if (g_ledUpdateSemaphore == NULL) g_ledUpdateSemaphore = xSemaphoreCreateBinary();
    if (g_neoUpdateSemaphore == NULL) g_neoUpdateSemaphore = xSemaphoreCreateBinary();
    if (xBinarySemaphoreInternet == NULL) xBinarySemaphoreInternet = xSemaphoreCreateBinary();

    // 2. Init Hardware
    strip.begin();
    strip.show();
    
    // 3. Create Tasks
    
    // Task: Button to reset Config
    xTaskCreate(Task_Toogle_BOOT, "Toggle_BOOT", 4096, NULL, 2, NULL);

    // Task: Sensor & LCD (Task 3)
    xTaskCreatePinnedToCore(temp_humi_monitor, "TempMonitor", 4096, NULL, 2, NULL, 1);

    // Task: Webserver (Task 4)
    xTaskCreatePinnedToCore(webserver_task, "Webserver", 8192, NULL, 2, NULL, 1);

    // Task: Network Manager (Handles WiFi connection)
    xTaskCreatePinnedToCore(network_manager_task, "NetManager", 4096, NULL, 5, NULL, 1);

    Serial.println("Project 3 & 4 Initialized.");
    vTaskDelete(NULL);
}

void loop_task_3_4() {
    vTaskDelay(1000);
}