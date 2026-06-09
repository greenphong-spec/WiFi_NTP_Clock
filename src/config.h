#pragma once

// WiFi
#define WIFI_SSID        "Phong Linh"
#define WIFI_PASS        "11012022"
#define WIFI_TIMEOUT_MS  20000

// NTP / timezone (ICT = UTC+7, Ho Chi Minh City)
#define NTP_SERVER  "pool.ntp.org"
#define TZ_INFO     "ICT-7"

// Touch controller pins — XPT2046 on HSPI bus (2-USB CYD variant)
#define TOUCH_SCLK  25
#define TOUCH_MISO  39
#define TOUCH_MOSI  32
#define TOUCH_CS    33
#define TOUCH_IRQ   36

// Screen center at rotation=1 (landscape 320×240)
#define CX  160
#define CY  120

// Analog clock geometry
#define CLOCK_R  108
#define HR_LEN    55
#define MIN_LEN   80
#define SEC_LEN   95
