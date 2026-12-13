#pragma once

// PIR output pin. GPIO 22 is broken out on the CN1/P3 headers of the
// ESP32-3248S035 and is not used by the TFT, touch or SD card.
// (GPIO 35 on P3 also works, it is input-only which is fine for a PIR.)
#ifndef PIN_PIR
#define PIN_PIR 22
#endif
// Backlight pin is TFT_BL, set with the other display pins in platformio.ini.

#define HOSTNAME "deskdash"

// Guimaraes
#define WEATHER_LAT "41.44"
#define WEATHER_LON "-8.29"
#define WEATHER_REFRESH_MS (15UL * 60UL * 1000UL)

#define TZ_INFO "WET0WEST,M3.5.0/1,M10.5.0"
#define NTP_SERVER "pt.pool.ntp.org"

#define SPOTIFY_POLL_MS 5000UL

#define SCREEN_OFF_MS (5UL * 60UL * 1000UL)

#define HYPED_TIMEOUT_S (15 * 60)
#define SLEEPY_AFTER_S (3 * 3600)
#define SAD_AFTER_S (2 * 86400)
#define NIGHT_START_H 23
#define NIGHT_END_H 7

#define BUDDY_FRAME_MS 250
