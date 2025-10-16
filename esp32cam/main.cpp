#include <Arduino.h>
#include "iot/iot.h"
#include "camserver/AsyncCam.hpp"

void setup () {
  Serial.begin(115200);
  initWiFi ();
  // initWiFiManually(MANUAL_SSID, MANUAL_PASSWORD);
  initBlynk ();
  initCam ();
  addRequestHandlers ();
  beginServer ();
  showStreamURL();
}

void loop () {
  runBlynk ();
  handleClient ();
  watchSignalStrength ();
}

void initWiFi () {
  WiFi.mode(WIFI_STA);
  char *apName = (char *) ACCESS_POINT_NAME;
  bool isConnected = wm.autoConnect(apName, (char *) ACCESS_POINT_PASSWORD);
  if (isConnected) {
    if (checkInternetAvailability()) {
      IPAddress ipv4 = WiFi.localIP();
      Serial.printf("[INFO] IP address: %d.%d.%d.%d", ipv4[0], ipv4[1], ipv4[2], ipv4[3]);
    } else {
      wm.resetSettings();
      wm.reboot();
    }
  } else {
    Serial.println("[**FAILED**] Could not connect to a WiFi network :(");
  }
}	

void initWiFiManually(char *ssid, char *password) {
  WiFi.mode(WIFI_STA);
  WiFi.begin(ssid, password);
  while (WiFi.status ()! = WL_CONNECTED) {
    delay (100);
  }
}

void initBlynk() {
  Blynk.config((char *) BLYNK_AUTH_TOKEN, (char *) BLYNK_CUSTOM_HOST_NAME, BLYNK_CUSTOM_PORT);
  Blynk.connect();
  blynkTimer.setInterval(1000L, watchSignalStrength);
}

void runBlynk() {
  Blynk.run();
  blynkTimer.run();
}

void watchSignalStrength() {
  int strength = WiFi.RSSI();
  char messageQuality[64];
  if (strength > -30)
    snprintf(messageQuality, sizeof(messageQuality), "Excellent (%d)", strength);
  else if (strength > -60)
    snprintf(messageQuality, sizeof(messageQuality), "Good (%d)", strength);
  else if (strength > -70)
    snprintf(messageQuality, sizeof(messageQuality), "Weak (%d)", strength);
  else if (strength > -80)
    snprintf(messageQuality, sizeof(messageQuality), "Very Weak (%d)", strength);
  else
    snprintf(messageQuality, sizeof(messageQuality), "Unusable (%d)", strength);
  sendSignalStrengthBlynk(messageQuality);
}

void initCam(int minWidth, int minHeight, int quality) {
  Resolution initialResolution = Resolution:: find(minWidth, minHeight);
  Config config;
  config.setPins(pins::AiThinker);
  config.setResolution(initialResolution);
  config.setJpeg(quality);
  if (! Camera.begin(config)) {
    delay (3000);
    ESP.restart();
  }
}

void beginServer() {
  beginOTA(&server);
  server.begin();
}

void showStreamURL() {
  IPAddress ipv4 = WiFi.localIP();
  char url[64];
  snprintf(url, sizeof(url), "http://%d.%d.%d.%d/cam.mjpeg", ipv4[0], ipv4[1], ipv4[2], ipv4[3]);
  sendStreamURLBlynk(url);
}	

void sendStreamURLBlynk(char *url) {
  Blynk.virtualWrite(V2, url);
  setStreamURLBlynkProperty(url);
}

void setStreamURLBlynkProperty(char *url) {
  Blynk.setProperty(V4, "url", url);
}






  
