#pragma once

// WiFi — WIFI_SSID / WIFI_PASS live in secrets.h, which is gitignored.
// Copy secrets.example.h to secrets.h and fill in your own network.
#include "secrets.h"
#define WIFI_TIMEOUT_MS  20000

// NTP / timezone (ICT = UTC+7, Ho Chi Minh City)
// Three servers so one slow or unreachable host cannot hold up the sync.
#define NTP_SERVER   "pool.ntp.org"
#define NTP_SERVER2  "time.google.com"
#define NTP_SERVER3  "time.cloudflare.com"
#define TZ_INFO      "ICT-7"

// Touch controller pins — XPT2046 on HSPI bus (2-USB CYD variant)
#define TOUCH_SCLK  25
#define TOUCH_MISO  39
#define TOUCH_MOSI  32
#define TOUCH_CS    33
#define TOUCH_IRQ   36

// Pressure floor for a real press, measured on THIS panel: idle reads
// z ~= 590, normal taps log z ~= 1510-1720. The XPT2046 library's own
// Z_THRESHOLD of 300 sits below our idle baseline, so ts.touched() is stuck
// true and must not be used directly — compare against this instead.
// Sits midway between idle and the lightest observed tap, so a soft press
// still registers without the idle baseline ever creeping over the line.
#define TOUCH_Z_MIN  1050

// Screen center at rotation=1 (landscape 320×240)
#define CX  160
#define CY  120

// Analog clock geometry
#define CLOCK_R  108
#define HR_LEN    55
#define MIN_LEN   80
#define SEC_LEN   95
