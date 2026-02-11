#include "temp_humi_monitor.h"
#include <ArduinoJson.h>
#include "task_webserver.h"
#include "global.h" // Ensure this is included to see the 'lcd' from global.cpp

#define I2C_SDA_PIN 11
#define I2C_SCL_PIN 12

// DELETE THIS LINE: LiquidCrystal_I2C lcd(39,16,2); 
// We use the 'lcd' object already created in global.cpp

DHT20 dht20_monitor; // Renamed to ensure no conflict with other tasks

void temp_humi_monitor(void *pvParameters) {

    Wire.begin(I2C_SDA_PIN, I2C_SCL_PIN);
    lcd.begin(); // Uses the global lcd object
    dht20_monitor.begin();

    lcd.backlight();
    lcd.setCursor(0, 0);
    lcd.print("Dang khoi tao...");
    vTaskDelay(pdMS_TO_TICKS(1000));

    StaticJsonDocument<128> jsonDoc;

    while (1) {
        dht20_monitor.read();
        
        float temperature = dht20_monitor.getTemperature();
        float humidity = dht20_monitor.getHumidity();

        // Check if any reads failed
        if (isnan(temperature) || isnan(humidity)) {
            Serial.println("[Task 3] Loi: Khong doc duoc DHT20!");
            temperature = humidity =  -1;
        }

        // Take Mutex to update global variables safely
        if (xSemaphoreTake(g_sensorMutex, portMAX_DELAY) == pdTRUE)
        {
            glob_temperature = temperature;
            glob_humidity = humidity;
            xSemaphoreGive(g_sensorMutex);
            
            // Notify other tasks if data is valid
            if (temperature != -1) {
                xSemaphoreGive(g_ledUpdateSemaphore);
                xSemaphoreGive(g_neoUpdateSemaphore);
            }
        }

        // Print to Serial
        Serial.print("[Task 3] Humidity: ");
        Serial.print(humidity);
        Serial.print("%  Temperature: ");
        Serial.print(temperature);
        Serial.println("°C");
        
        // Update LCD
        lcd.clear();
        lcd.setCursor(0, 0);
        lcd.print("Temp: " + String(temperature) + "C");
        lcd.setCursor(0, 1);
        
        if (temperature > 35.0) {
            lcd.print("> CANH BAO NONG <");
        } 
        else if (temperature < 15.0) {
            lcd.print("> CANH BAO LANH <");
        } 
        else {
            lcd.print("Humid: " + String(humidity) + "%");
        }

        // Send Data via WebSocket
        if (temperature != -1) {
            jsonDoc["page"] = "home";
            jsonDoc["temp"] = temperature;
            jsonDoc["humi"] = humidity;

            String jsonString;
            serializeJson(jsonDoc, jsonString);

            Webserver_sendata(jsonString);
        }
        
        // Loop delay (5 seconds)
        vTaskDelay(pdMS_TO_TICKS(5000));
    }
}