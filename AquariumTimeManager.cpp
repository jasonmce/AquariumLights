#include "AquariumTimeManager.h"

namespace {
const time_t MIN_VALID_EPOCH = 8 * 60 * 60;
}

AquariumTimeManager::AquariumTimeManager(
  const char* wifiSsid,
  const char* wifiPassword,
  const char* ntpServer1,
  const char* ntpServer2,
  const char* tzInfo
)
  : _wifiSsid(wifiSsid),
    _wifiPassword(wifiPassword),
    _ntpServer1(ntpServer1),
    _ntpServer2(ntpServer2),
    _tzInfo(tzInfo),
    _wifiConnected(false),
    _timeSynced(false),
    _ntpConfigured(false),
    _lastWiFiAttemptMs(0),
    _lastNtpCheckMs(0) {
}

void AquariumTimeManager::begin() {
  WiFi.mode(WIFI_STA);

  setenv("TZ", _tzInfo, 1);
  tzset();

  beginWiFiConnect();
}

void AquariumTimeManager::update() {
  wl_status_t status = WiFi.status();
  const bool wasConnected = _wifiConnected;
  _wifiConnected = (status == WL_CONNECTED);

  if (!_wifiConnected) {
    // Allow the asynchronous connection attempt to finish before retrying.
    if (millis() - _lastWiFiAttemptMs >= 10000UL) {
      beginWiFiConnect();
    }
    return;
  }

  if (!wasConnected) Serial.println("Wi-Fi connected");
  configureTimeIfNeeded();

  checkTimeSync();
}

bool AquariumTimeManager::isWiFiConnected() const {
  return _wifiConnected;
}

bool AquariumTimeManager::isTimeAvailable() {
  struct tm timeinfo;
  return readLocalTime(timeinfo, 0);
}

bool AquariumTimeManager::hasEverSyncedTime() const {
  return _timeSynced;
}

bool AquariumTimeManager::getLocalTimeInfo(struct tm& timeinfo) {
  return readLocalTime(timeinfo, 0);
}

int AquariumTimeManager::getMinutesSinceMidnight() {
  struct tm timeinfo;
  if (!readLocalTime(timeinfo, 0)) {
    return -1;
  }

  return (timeinfo.tm_hour * 60) + timeinfo.tm_min;
}

int AquariumTimeManager::getSecondsSinceMidnight() {
  struct tm timeinfo;
  return readLocalTime(timeinfo, 0)
    ? (timeinfo.tm_hour * 60  * 60) + (timeinfo.tm_min * 60) + timeinfo.tm_sec
    : -1;
}


String AquariumTimeManager::getFormattedTime() {
  struct tm timeinfo;
  if (!readLocalTime(timeinfo, 0)) {
    return "Time unavailable";
  }

  char buffer[32];
  strftime(buffer, sizeof(buffer), "%H:%M:%S", &timeinfo);
  return String(buffer);
}

void AquariumTimeManager::printStatus(Stream& out) {
  out.print("Wi-Fi: ");
  out.print(_wifiConnected ? "connected" : "disconnected");
  out.print(" | NTP synced: ");
  out.print(_timeSynced ? "yes" : "no");

  if (_wifiConnected) {
    out.print(" | IP: ");
    out.print(WiFi.localIP());
  }

  struct tm timeinfo;
  if (readLocalTime(timeinfo, 0)) {
    char buffer[32];
    strftime(buffer, sizeof(buffer), "%H:%M:%S", &timeinfo);
    out.print(" | Local time: ");
    out.print(buffer);
    out.print(" | Minutes since midnight: ");
    out.print((timeinfo.tm_hour * 60) + timeinfo.tm_min);
  } else {
    out.print(" | Local time unavailable");
  }

  out.println();
}

void AquariumTimeManager::beginWiFiConnect() {
  _lastWiFiAttemptMs = millis();
  Serial.print("Attempting Wi-Fi connection to ");
  Serial.println(_wifiSsid);

  WiFi.disconnect(false, false);
  WiFi.begin(_wifiSsid, _wifiPassword);
}

void AquariumTimeManager::configureTimeIfNeeded() {
  if (_ntpConfigured) {
    return;
  }

  Serial.println("Configuring NTP time...");
  setenv("TZ", _tzInfo, 1);
  tzset();
#if defined(ARDUINO_ARCH_ESP32) || defined(ARDUINO_ARCH_ESP8266)
  configTzTime(_tzInfo, _ntpServer1, _ntpServer2);
#else
  configTime(0, 0, _ntpServer1, _ntpServer2);
#endif
  _ntpConfigured = true;
  _lastNtpCheckMs = 0;
}

void AquariumTimeManager::checkTimeSync() {
  struct tm timeinfo;
  bool ok = readLocalTime(timeinfo, 0);

  if (ok && !_timeSynced) {
    _timeSynced = true;
    Serial.println("Time synchronized from NTP.");
    char buffer[48];
    strftime(buffer, sizeof(buffer), "%A, %B %d %Y %H:%M:%S", &timeinfo);
    Serial.println(buffer);
  }
}

bool AquariumTimeManager::readLocalTime(struct tm& timeinfo, unsigned long timeoutMs) {
  unsigned long startMs = millis();

  while (true) {
    time_t now = time(nullptr);
    // Serial.print("now: ");
    // Serial.println(now);
    if (now >= MIN_VALID_EPOCH) {
      localtime_r(&now, &timeinfo);
      return true;
    }

    if (timeoutMs == 0 || (millis() - startMs) >= timeoutMs) {
      return false;
    }

    delay(10);
    yield();
  }
}
