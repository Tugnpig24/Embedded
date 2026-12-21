// Sao chep file nay thanh secrets.h roi dien gia tri that. secrets.h da nam trong .gitignore - KHONG commit.
#pragma once
#define WIFI_SSID  "ten-wifi"                        // mang 2.4 GHz (ESP32 khong bat duoc 5 GHz)
#define WIFI_PASS  "mat-khau-wifi"
#define TB_HOST    "thingsboard.cloud"               // hostname ThingsBoard (HTTP Device API qua HTTPS cong 443)
// Moi node STM32 = 1 thiet bi ThingsBoard rieng: Devices -> tao 2 thiet bi -> Copy access token cua tung thiet bi.
#define TB_TOKEN_NODE1  "ACCESS_TOKEN_THIET_BI_NODE_1"   // node co PB15 noi GND  (NODE_ID = 1)
#define TB_TOKEN_NODE2  "ACCESS_TOKEN_THIET_BI_NODE_2"   // node co PB15 de ho    (NODE_ID = 2)
