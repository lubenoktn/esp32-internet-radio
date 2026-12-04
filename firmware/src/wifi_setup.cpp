#include "wifi_setup.h"
#include "config.h"
#include <WiFi.h>
#include <WiFiManager.h>
#include "i18n.h"

namespace {
  WiFiManager wm;
  WifiSetup::StatusFn statusFn = nullptr;

  void onPortal(WiFiManager*) {
    if (statusFn) statusFn(L("Nastav WiFi: pripoj sa", "Nastav WiFi: připoj se", "Set up WiFi: join"), (String(L("k sieti ", "k síti ", "network ")) + WIFI_AP_NAME).c_str());
  }
}

namespace WifiSetup {

bool begin(StatusFn status) {
  statusFn = status;
  WiFi.mode(WIFI_STA);
  WiFi.setSleep(false);              // menej výpadkov pri streamovaní

  wm.setConnectTimeout(WIFI_CONNECT_TIMEOUT_S);
  wm.setConfigPortalTimeout(WIFI_PORTAL_TIMEOUT_S);
  wm.setAPCallback(onPortal);
  wm.setTitle("Internetove radio");

  if (statusFn) statusFn(L("Pripájam WiFi...", "Připojuji WiFi...", "Connecting WiFi..."), "");
  const char* pass = (WIFI_AP_PASSWORD[0] ? WIFI_AP_PASSWORD : nullptr);
  bool ok = wm.autoConnect(WIFI_AP_NAME, pass);
  if (ok && statusFn) statusFn(L("WiFi pripojená", "WiFi připojena", "WiFi connected"), WiFi.localIP().toString().c_str());
  return ok;
}

bool connected() { return WiFi.status() == WL_CONNECTED; }

void resetSettings() {
  wm.resetSettings();
  delay(300);
  ESP.restart();
}

String ip()   { return WiFi.localIP().toString(); }
String ssid() { return WiFi.SSID(); }
int rssi()    { return WiFi.RSSI(); }

}
