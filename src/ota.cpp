#include "ota.h"

#include <ArduinoJson.h>
#include <HTTPClient.h>
#include <HTTPUpdate.h>
#include <WiFiClientSecure.h>
#include <esp_ota_ops.h>

#include "config.h"
#include "display.h"
#include "web.h"

String gOtaError;
static bool requested = false;

// Root certificates that ship with the ESP32 framework. Unlike the flight
// data, firmware must come from the real GitHub, so certificates are checked.
extern const uint8_t caBundle[] asm("_binary_x509_crt_bundle_start");

// Stops the Arduino core from approving new firmware the moment it starts.
// otaConfirmBoot() does it once Wi-Fi and the web app are up; if the board
// restarts before that, the bootloader goes back to the previous firmware.
extern "C" bool verifyRollbackLater() { return true; }

void otaConfirmBoot() { esp_ota_mark_app_valid_cancel_rollback(); }

void otaRequest() {
  gOtaError = "";
  requested = true;
}

bool otaLatest(String& version) {
  WiFiClientSecure client;
  client.setCACertBundle(caBundle);
  HTTPClient http;
  http.setTimeout(8000);
  http.setConnectTimeout(6000);
  if (!http.begin(client, "https://api.github.com/repos/" OTA_REPO "/releases/latest")) return false;
  http.setUserAgent(HTTP_USER_AGENT);
  int code = http.GET();
  String tag;
  if (code == 200) {
    JsonDocument filter, doc;
    filter["tag_name"] = true;
    if (!deserializeJson(doc, http.getString(), DeserializationOption::Filter(filter)))
      tag = doc["tag_name"] | "";
  }
  http.end();
  Serial.printf("[ota] latest release: %d %s\n", code, tag.c_str());
  if (!tag.startsWith("v")) return false;
  version = tag.substring(1);
  return true;
}

void otaLoop() {
  if (!requested) return;
  requested = false;

  String version;
  if (!otaLatest(version)) {
    gOtaError = "couldn't reach GitHub";
    return;
  }
  drawMessage("Updating", "starting...", "", "don't unplug");

  WiFiClientSecure client;
  client.setCACertBundle(caBundle);
  httpUpdate.setFollowRedirects(HTTPC_STRICT_FOLLOW_REDIRECTS);
  httpUpdate.onProgress([](int done, int total) {
    static int shown = -1;
    int pct = total > 0 ? (int)(done * 100LL / total) / 5 * 5 : 0;
    if (pct == shown) return;
    shown = pct;
    drawMessage("Updating", (String(pct) + "%").c_str(), "", "don't unplug");
  });
  // Restarts into the new firmware on success, so returning means it failed.
  httpUpdate.update(client, "https://github.com/" OTA_REPO "/releases/download/v" + version + "/firmware.bin");
  gOtaError = httpUpdate.getLastErrorString();
  Serial.printf("[ota] failed: %s\n", gOtaError.c_str());
  gRedraw = true;
}
