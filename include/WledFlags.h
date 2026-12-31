#pragma once
#include <Arduino.h>
#include <HTTPClient.h>

static const char* WLED_HOSTS[3] = {
  "http://192.168.1.50/json/state", // Left 8x8 WLED
  "http://192.168.1.174/json/state", // Center 8x8 WLED
  "http://192.168.1.53/json/state"  // Right 8x8 WLED
};

inline void sendWledFlags(uint8_t flag) {
  char payload[96];

  // F1 UDP flag codes: 1=Green, 2=Blue, 3=Yellow, 4=Red (adjust if yours differ)
  if (flag == 1) {
    snprintf(payload, sizeof(payload), "{\"on\":true,\"bri\":120,\"seg\":[{\"col\":[[0,255,0]]}]}");
  } else if (flag == 2) {
    snprintf(payload, sizeof(payload), "{\"on\":true,\"bri\":120,\"seg\":[{\"col\":[[0,100,255]]}]}");
  } else if (flag == 3) {
    snprintf(payload, sizeof(payload), "{\"on\":true,\"bri\":120,\"seg\":[{\"col\":[[255,200,0]]}]}");
  } else if (flag == 4) {
    snprintf(payload, sizeof(payload), "{\"on\":true,\"bri\":120,\"seg\":[{\"col\":[[255,0,0]]}]}");
  } else {
    snprintf(payload, sizeof(payload), "{\"on\":false}");
  }

  for (int i = 0; i < 3; i++) {
    HTTPClient http;
    http.setTimeout(150);
    http.begin(WLED_HOSTS[i]);
    http.addHeader("Content-Type", "application/json");
    http.POST(payload);
    http.end();
  }
}
