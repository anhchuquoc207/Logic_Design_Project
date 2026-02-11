#include <task_handler.h>
#include <ArduinoJson.h>
#include "task_check_info.h"
#include "task_webserver.h"

void handleWebSocketMessage(String message)
{
    Serial.println(message);
    StaticJsonDocument<256> doc;

    DeserializationError error = deserializeJson(doc, message);
    if (error)
    {
        Serial.println("❌ Lỗi parse JSON!");
        return;
    }
    JsonObject value = doc["value"];
    if (doc["page"] == "device")
    {
        if (!value.containsKey("gpio") || !value.containsKey("status"))
        {
            Serial.println("⚠️ JSON thiếu thông tin gpio hoặc status");
            return;
        }

        int gpio = value["gpio"];
        String status = value["status"].as<String>();
        bool is_on = status.equalsIgnoreCase("ON");

        Serial.printf("⚙️ Điều khiển GPIO %d → %s\n", gpio, status.c_str());

        // === SỬA ĐỔI: Thêm logic cho NeoPixel ===
        if (gpio == LED_GPIO) // (GPIO 48 - Đèn D13)
        {
            pinMode(gpio, OUTPUT);
            digitalWrite(gpio, is_on ? HIGH : LOW);
            Serial.printf("🔆 GPIO %d %s\n", gpio, status.c_str());
        }
        else if (gpio == NEO_PIN) // (GPIO 45 - Đèn NeoPixel)
        {
            // (Không cần pinMode cho NeoPixel)
            if (is_on) {
                // Bật đèn NeoPixel màu Trắng
                strip.setPixelColor(0, strip.Color(255, 255, 255)); 
            } else {
                strip.clear(); // Tắt đèn NeoPixel
            }
            strip.show(); // Gửi lệnh đến đèn
            Serial.printf("💡 NeoPixel (GPIO %d) %s\n", gpio, status.c_str());
        }
        else // (Xử lý cho các chân GPIO khác nếu bạn cắm thêm)
        {
            pinMode(gpio, OUTPUT);
            digitalWrite(gpio, is_on ? HIGH : LOW);
            Serial.printf("💤 GPIO %d %s\n", gpio, status.c_str());
        }
    }
    else if (doc["page"] == "setting")
    {
        String WIFI_SSID = doc["value"]["ssid"].as<String>();
        String WIFI_PASS = doc["value"]["password"].as<String>();
        String CORE_IOT_TOKEN = doc["value"]["token"].as<String>();
        String CORE_IOT_SERVER = doc["value"]["server"].as<String>();
        String CORE_IOT_PORT = doc["value"]["port"].as<String>();

        Serial.println("📥 Nhận cấu hình từ WebSocket:");
        Serial.println("SSID: " + WIFI_SSID);
        Serial.println("PASS: " + WIFI_PASS);
        Serial.println("TOKEN: " + CORE_IOT_TOKEN);
        Serial.println("SERVER: " + CORE_IOT_SERVER);
        Serial.println("PORT: " + CORE_IOT_PORT);

        // 👉 Gọi hàm lưu cấu hình
        Save_info_File(WIFI_SSID, WIFI_PASS, CORE_IOT_TOKEN, CORE_IOT_SERVER, CORE_IOT_PORT);

        // Phản hồi lại client (tùy chọn)
        String msg = "{\"status\":\"ok\",\"page\":\"setting_saved\"}";
        ws.textAll(msg);
    }
}
