#include <Arduino.h>
#include <WiFi.h>
#include "projects.h"

// --- CONFIGURATION ---
const char* ssid     = "Nokia 3310";  // Case sensitive, space is okay
const char* password = "freewifi";    // Case sensitive

// --- SETUP FUNCTION ---
void setup_credit_4() {
  Serial.begin(115200);
  delay(1000); 

  Serial.println("\n--- CREDIT 4: Wi-Fi Station Mode ---");
  Serial.print("Connecting to ");
  Serial.println(ssid);

  // 1. Set Wi-Fi mode to Station (STA)
  WiFi.mode(WIFI_STA);
  
  // 2. Begin connection
  WiFi.begin(ssid, password);

  // 3. Wait for connection
  int retry_count = 0;
  while (WiFi.status() != WL_CONNECTED) {
    delay(500);
    Serial.print(".");
    retry_count++;
    
    // Optional: Reset wifi if it gets stuck for too long (e.g., 20 dots)
    if (retry_count > 20) {
        Serial.println("\nRetry connection...");
        WiFi.disconnect();
        WiFi.begin(ssid, password);
        retry_count = 0;
    }
  }

  // 4. Success! Print details
  Serial.println("");
  Serial.println("✅ WiFi connected");
  Serial.print("👉 IP address: ");
  Serial.println(WiFi.localIP());
  
  Serial.print("👉 RSSI (Signal Strength): ");
  Serial.print(WiFi.RSSI());
  Serial.println(" dBm");
}

// --- LOOP FUNCTION ---
void loop_credit_4() {
    if(WiFi.status() != WL_CONNECTED) {
        Serial.println("❌ WiFi Lost! Reconnecting...");
        WiFi.reconnect();
    }
    delay(5000); 
}