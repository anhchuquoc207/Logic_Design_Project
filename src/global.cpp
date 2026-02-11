#include "global.h"

// --- VARS ---
float glob_temperature = 0.0;
float glob_humidity = 0.0;
SemaphoreHandle_t xDataMutex = NULL; 

SemaphoreHandle_t g_sensorMutex = NULL;
SemaphoreHandle_t g_ledUpdateSemaphore = NULL;
SemaphoreHandle_t g_neoUpdateSemaphore = NULL;
SemaphoreHandle_t xBinarySemaphoreInternet = NULL;

String WIFI_SSID = "";
String WIFI_PASS = "";
String CORE_IOT_TOKEN = "";
String CORE_IOT_SERVER = "";
String CORE_IOT_PORT = "";
boolean isWifiConnected = false;

// --- HARDWARE INSTANCES ---
// Initialize NeoPixel globally so task_handler can see it
Adafruit_NeoPixel strip(NEO_COUNT, NEO_PIN, NEO_GRB + NEO_KHZ800);

// Initialize LCD globally
LiquidCrystal_I2C lcd(0x27, 16, 2); // Check address 0x27 or 0x3F