#include "task_webserver.h"
#include "task_handler.h"
#include <ArduinoJson.h>
#include <ElegantOTA.h>
#include "global.h"

AsyncWebServer server(80);
AsyncWebSocket ws("/ws");

bool webserver_isrunning = false;

void webserver_task(void *pvParameters)
{
  Serial.println("[Webserver Task] Khoi dong... DANG CHO tin hieu mang...");

  // Task này sẽ "ngủ" (block) tại đây.
  // Nó sẽ chỉ chạy tiếp khi 'network_manager_task' (ưu tiên 5)
  // khởi động xong WiFi (AP hoặc STA) và "Give" semaphore.
  if (xSemaphoreTake(xBinarySemaphoreInternet, portMAX_DELAY) == pdTRUE)
  {
      Serial.println("[Webserver Task] DA NHAN tin hieu mang. Khoi dong server.");
      
      // Vòng lặp chính (CHỈ CHẠY SAU KHI CÓ SEMAPHORE)
      while (1)
      {
        // Gọi hàm reconnect (hàm này sẽ tự khởi động server nếu chưa chạy)
        Webserver_reconnect();

        // Ngủ 50ms để nhường CPU
        vTaskDelay(pdMS_TO_TICKS(50));
      }
  }
}

void Webserver_sendata(String data)
{
    if (ws.count() > 0)
    {
        ws.textAll(data); // Gửi đến tất cả client đang kết nối
        Serial.println("📤 Đã gửi dữ liệu qua WebSocket: " + data);
    }
    else
    {
        Serial.println("⚠️ Không có client WebSocket nào đang kết nối!");
    }
}

void onEvent(AsyncWebSocket *server, AsyncWebSocketClient *client, AwsEventType type, void *arg, uint8_t *data, size_t len)
{
    if (type == WS_EVT_CONNECT)
    {
        Serial.printf("WebSocket client #%u connected from %s\n", client->id(), client->remoteIP().toString().c_str());
    }
    else if (type == WS_EVT_DISCONNECT)
    {
        Serial.printf("WebSocket client #%u disconnected\n", client->id());
    }
    else if (type == WS_EVT_DATA)
    {
        AwsFrameInfo *info = (AwsFrameInfo *)arg;

        if (info->opcode == WS_TEXT)
        {
            String message;
            message += String((char *)data).substring(0, len);
            // parseJson(message, true);
            handleWebSocketMessage(message);
        }
    }
}

void connnectWSV()
{
    ws.onEvent(onEvent);
    server.addHandler(&ws);
    server.on("/", HTTP_GET, [](AsyncWebServerRequest *request)
              { request->send(LittleFS, "/index.html", "text/html"); });
    server.on("/script.js", HTTP_GET, [](AsyncWebServerRequest *request)
              { request->send(LittleFS, "/script.js", "application/javascript"); });
    server.on("/styles.css", HTTP_GET, [](AsyncWebServerRequest *request)
              { request->send(LittleFS, "/styles.css", "text/css"); });
    server.begin();
    ElegantOTA.begin(&server);
    webserver_isrunning = true;
}

void Webserver_stop()
{
    ws.closeAll();
    server.end();
    webserver_isrunning = false;
}

void Webserver_reconnect()
{
    if (!webserver_isrunning)
    {
        connnectWSV();
    }
    ElegantOTA.loop();
}
