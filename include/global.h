#ifndef __GLOBAL_H__
#define __GLOBAL_H__

#include <Arduino.h>
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "freertos/semphr.h"
#include <Adafruit_NeoPixel.h>
#include <LiquidCrystal_I2C.h>

// --- YOUR GLOBALS ---
extern float glob_temperature;
extern float glob_humidity;
extern SemaphoreHandle_t xDataMutex; 

// --- FRIEND'S GLOBALS ---
extern SemaphoreHandle_t g_sensorMutex;
extern SemaphoreHandle_t g_ledUpdateSemaphore;
extern SemaphoreHandle_t g_neoUpdateSemaphore;
extern SemaphoreHandle_t xBinarySemaphoreInternet;

// --- HARDWARE OBJECTS ---
extern Adafruit_NeoPixel strip;
extern LiquidCrystal_I2C lcd;

// --- WIFI CONFIG ---
extern String WIFI_SSID;
extern String WIFI_PASS;
extern String CORE_IOT_TOKEN;
extern String CORE_IOT_SERVER;
extern String CORE_IOT_PORT;
extern boolean isWifiConnected;

// --- PIN DEFS ---
#define LED_GPIO 48
#define NEO_PIN 45
#define NEO_COUNT 1

#endif