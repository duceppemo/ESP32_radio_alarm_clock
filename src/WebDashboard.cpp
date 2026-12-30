#include "WebDashboard.h"

#include <cstring>

#include <ArduinoJson.h>
#include <ElegantOTA.h>
#include <ESPmDNS.h>
#include <Preferences.h>
#include <WiFi.h>
#include <esp_random.h>
#include <esp_sntp.h>
#include <time.h>

#include "DashboardPage.h"
#include "StateLock.h"

namespace {
// Written from the SNTP sync callback (which runs on lwIP's tcpip task,
// not loop()), read from update() -- each is a single aligned 32-bit/bool
// store, atomic on this core, so no lock needed. File-scope rather than
// members because the callback takes no user argument.
volatile bool sSntpEverSynced = false;
volatile uint32_t sLastSntpSyncMs = 0;
void onSntpSynced(struct timeval *) {
  sLastSntpSyncMs = millis();
  sSntpEverSynced = true;
}
bool sntpFresh() {
  return sSntpEverSynced && millis() - sLastSntpSyncMs <= NetConfig::NtpFreshnessMs;
}

constexpr const char *kWifiNamespace = "wifi";
constexpr const char *kSsidKey = "ssid";
constexpr const char *kPasswordKey = "password";

constexpr const char *kAuthNamespace = "auth";
constexpr const char *kAuthUserKey = "user";
constexpr const char *kAuthPassKey = "pass";

const char *alarmStateName(AlarmState state) {
  switch (state) {
    case AlarmState::Ringing:
      return "ringing";
    case AlarmState::Snoozed:
      return "snoozed";
    default:
      return "idle";
  }
}

const char *wakeSourceName(WakeSource source) {
  switch (source) {
    case WakeSource::ClassicBeep:
      return "beep";
    case WakeSource::Chime:
      return "chime";
    default:
      return "radio";
  }
}

WakeSource wakeSourceFromName(const String &name) {
  if (name == "beep") return WakeSource::ClassicBeep;
  if (name == "chime") return WakeSource::Chime;
  return WakeSource::Radio;
}

void sendOk(AsyncWebServerRequest *request) {
  request->send(200, "application/json", "{\"ok\":true}");
}

// message must be a plain literal -- it goes into the JSON unescaped.
void sendError(AsyncWebServerRequest *request, int code, const char *message) {
  request->send(code, "application/json",
                String("{\"ok\":false,\"error\":\"") + message + "\"}");
}

// An integer field, range-checked as an int *before* it is narrowed to the
// uint8_t/uint16_t the setters take. Casting first let 256 through as 0
// and 300 as 44, with an "ok" reply. False if the field is missing, not an
// integer, or out of range.
bool readInt(JsonVariantConst field, int low, int high, int &out) {
  if (!field.is<int>()) return false;
  int value = field.as<int>();
  if (value < low || value > high) return false;
  out = value;
  return true;
}
}  // namespace

WebDashboard::WebDashboard(AlarmClock &alarms, RadioTuner &radio, RTC_DS3231 *rtc,
                           BatteryMonitor *battery, TimezoneStore &timezone, RegionStore &region,
                           TimeFormatStore &timeFormat)
    : alarms_(alarms),
      radio_(radio),
      rtc_(rtc),
      battery_(battery),
      timezone_(timezone),
      region_(region),
      timeFormat_(timeFormat) {}

void WebDashboard::begin() {
  loadOrCreateAdminCredentials();
  // OTA (firmware flashing) is the highest-risk action here, so it's always
  // gated -- unlike the rest of the dashboard, which skips auth during
  // first-time setup (see requireAuth()).
  ElegantOTA.setAuth(adminUsername_.c_str(), adminPassword_.c_str());

  loadWifiCredentials(staSsid_, staPassword_);
  esp_sntp_set_time_sync_notification_cb(onSntpSynced);

  if (staSsid_.length() > 0 && connectStation(staSsid_, staPassword_)) {
    becomeStation();
  } else {
    startAccessPoint();
  }

  registerRoutes();
  ElegantOTA.begin(&server_);
  server_.begin();
}

void WebDashboard::update() {
  // No StateLock here -- this is only ever called from main.cpp's loop(),
  // which already holds one for the whole iteration (see StateLock.h).
  if (restartPending_ && millis() - restartRequestedMs_ >= NetConfig::RestartDelayMs) {
    ESP.restart();
  }

  if (apMode_) {
    if (staSsid_.length() > 0) {
      if (staRetryInFlight_ && WiFi.status() == WL_CONNECTED) {
        Serial.println("Joined the stored network from AP mode");
        becomeStation();
      } else if (WiFi.softAPgetStationNum() > 0) {
        // Someone has joined the setup AP -- most likely to enter corrected
        // credentials. A station join attempt scans channels and drags the
        // AP's channel along with it, which tends to drop that client, so
        // hold the retries off for as long as they're connected. (Not
        // confirmed on hardware that it does drop them; this is the
        // cautious reading.)
        if (staRetryInFlight_) {
          WiFi.disconnect();
          staRetryInFlight_ = false;
        }
        lastStaRetryMs_ = millis();
      } else if (millis() - lastStaRetryMs_ >= NetConfig::StaRetryIntervalMs) {
        // Non-blocking, alongside the AP -- see StaRetryIntervalMs. The
        // WiFi stack keeps trying to associate on its own after this; the
        // periodic re-issue just covers a stack that gave up.
        lastStaRetryMs_ = millis();
        WiFi.mode(WIFI_AP_STA);
        WiFi.begin(staSsid_.c_str(), staPassword_.c_str());
        staRetryInFlight_ = true;
      }
    }
  } else {
    if (WiFi.status() != WL_CONNECTED &&
        (lastWifiReconnectMs_ == 0 ||
         millis() - lastWifiReconnectMs_ >= NetConfig::WifiReconnectIntervalMs)) {
      // Non-blocking -- just (re)starts the association, doesn't wait for
      // it (unlike connectStation(), which is only used once, at begin()).
      lastWifiReconnectMs_ = millis();
      WiFi.reconnect();
    }

    // A timezone change reaches here from several places (this dashboard's
    // own routes, a settings import, the on-device Timezone screen), and
    // only some of them also raise the sync request -- so watch the
    // selection itself. Until startSntp() hands the new rule to libc, the
    // RTC keeps being corrected to the *old* zone's local time.
    if (ntpSyncRequested_ || timezone_.index() != appliedTimezoneIndex_) {
      ntpSyncRequested_ = false;
      startSntp();  // applies the TZ rule
      lastNtpCheckMs_ = millis();
      reconcileRtcWithNtp();
    } else if (millis() - lastNtpCheckMs_ >= NetConfig::NtpCheckIntervalMs) {
      lastNtpCheckMs_ = millis();
      reconcileRtcWithNtp();
    }
  }
  ElegantOTA.loop();
}

void WebDashboard::becomeStation() {
  apMode_ = false;
  staRetryInFlight_ = false;
  WiFi.softAPdisconnect(true);  // no-op when the AP was never up (boot-time join)
  WiFi.mode(WIFI_STA);
  if (MDNS.begin(NetConfig::MdnsHostname)) {
    MDNS.addService("http", "tcp", 80);
  }
  startSntp();
}

void WebDashboard::startSntp() {
  // Restarts the SNTP client (a fresh request goes out right away) and
  // sets the TZ rule libc uses for the UTC->local conversion. Doesn't wait
  // for anything -- the sync lands in onSntpSynced() whenever the server
  // answers, and reconcileRtcWithNtp() picks it up from there.
  configTzTime(timezone_.posixString(), NetConfig::NtpServer);
  appliedTimezoneIndex_ = timezone_.index();
}

bool WebDashboard::ntpLocalTime(DateTime &out) const {
  if (!sntpFresh()) return false;
  struct tm t;
  if (!getLocalTime(&t, 0)) return false;  // timeout 0: a single non-blocking read
  out = DateTime(t.tm_year + 1900, t.tm_mon + 1, t.tm_mday, t.tm_hour, t.tm_min, t.tm_sec);
  return true;
}

bool WebDashboard::currentTime(DateTime &out) const {
  if (rtc_ && rtcAvailable_) {
    // The DS3231 driver doesn't report a failed read -- it decodes whatever
    // bytes it was left with. isValid() rejects the impossible dates that
    // produces.
    DateTime t = rtc_->now();
    if (t.isValid()) {
      out = t;
      return true;
    }
  }
  return ntpLocalTime(out);
}

void WebDashboard::reconcileRtcWithNtp() {
  if (!rtc_ || !rtcAvailable_) return;
  DateTime ntpNow;
  if (!ntpLocalTime(ntpNow)) return;  // no fresh SNTP sync to trust
  int64_t delta = (int64_t)ntpNow.unixtime() - (int64_t)rtc_->now().unixtime();
  if (delta >= NetConfig::NtpAdjustThresholdSeconds ||
      delta <= -NetConfig::NtpAdjustThresholdSeconds) {
    rtc_->adjust(ntpNow);
    Serial.printf("RTC adjusted from NTP (%+lld s)\n", (long long)delta);
  }
  ntpSyncSucceededOnce_ = true;
}

String WebDashboard::statusLine() const {
  // No StateLock here -- only ever called from main.cpp's loop(), which
  // already holds one (see StateLock.h / WebDashboard::update()).
  if (apMode_) {
    // The AP itself is open (see startAccessPoint() -- no join password),
    // but the dashboard behind it needs the admin login for /update always,
    // and for everything once the device has been set up. The web page
    // only shows it during first-time setup -- this screen is the one place
    // it can always be read, and reading it takes being at the device.
    return String("AP: ") + NetConfig::ApSsid + "\n" + WiFi.softAPIP().toString() + "\nUser: " +
           adminUsername_ + "\nPass: " + adminPassword_;
  }
  return String("STA: ") + staSsid_ + "\n" + WiFi.localIP().toString() + "\n" +
         NetConfig::MdnsHostname + ".local";
}

bool WebDashboard::connectStation(const String &ssid, const String &password) {
  WiFi.mode(WIFI_STA);
  WiFi.begin(ssid.c_str(), password.c_str());
  uint32_t start = millis();
  while (WiFi.status() != WL_CONNECTED && millis() - start < NetConfig::StaConnectTimeoutMs) {
    delay(100);
  }
  return WiFi.status() == WL_CONNECTED;
}

void WebDashboard::startAccessPoint() {
  WiFi.mode(WIFI_AP);
  WiFi.softAP(NetConfig::ApSsid);
  apMode_ = true;
}

void WebDashboard::registerRoutes() {
  server_.on("/", HTTP_GET, [this](AsyncWebServerRequest *request) {
    StateLock lock(NetConfig::RouteLockTimeoutMs);
    if (!admit(request, lock, /*changesState=*/false)) return;
    // Streamed in library-chosen chunks (see AwsResponseFiller) instead of
    // handed to send() as one ~20KB buffer -- serving a static page this
    // size in a single copy is a documented source of async_tcp task
    // watchdog reboots in this library family (me-no-dev/ESPAsyncWebServer
    // #634, #1007 and similar); this is the same issue reducing the
    // dashboard's polling to one request/2s (see buildStatusJson()) didn't
    // fix, since it happens on this very first response.
    request->send("text/html", sizeof(kDashboardHtml) - 1,
                  [](uint8_t *buffer, size_t maxLen, size_t index) -> size_t {
                    size_t remaining = sizeof(kDashboardHtml) - 1 - index;
                    size_t toCopy = remaining < maxLen ? remaining : maxLen;
                    memcpy(buffer, kDashboardHtml + index, toCopy);
                    return toCopy;
                  });
  });

  server_.on("/api/status", HTTP_GET, [this](AsyncWebServerRequest *request) {
    StateLock lock(NetConfig::RouteLockTimeoutMs);
    if (!admit(request, lock, /*changesState=*/false)) return;
    request->send(200, "application/json", buildStatusJson());
  });

  server_.on("/api/radio", HTTP_GET, [this](AsyncWebServerRequest *request) {
    StateLock lock(NetConfig::RouteLockTimeoutMs);
    if (!admit(request, lock, /*changesState=*/false)) return;
    request->send(200, "application/json", buildRadioJson());
  });

  server_.on("/api/alarms", HTTP_GET, [this](AsyncWebServerRequest *request) {
    StateLock lock(NetConfig::RouteLockTimeoutMs);
    if (!admit(request, lock, /*changesState=*/false)) return;
    request->send(200, "application/json", buildAlarmsJson());
  });

  server_.on("/api/settings", HTTP_GET, [this](AsyncWebServerRequest *request) {
    StateLock lock(NetConfig::RouteLockTimeoutMs);
    if (!admit(request, lock, /*changesState=*/false)) return;
    request->send(200, "application/json", buildSettingsJson());
  });

  server_.on("/api/timezone", HTTP_GET, [this](AsyncWebServerRequest *request) {
    StateLock lock(NetConfig::RouteLockTimeoutMs);
    if (!admit(request, lock, /*changesState=*/false)) return;
    request->send(200, "application/json", buildTimezoneJson());
  });

  server_.on("/api/security", HTTP_GET, [this](AsyncWebServerRequest *request) {
    StateLock lock(NetConfig::RouteLockTimeoutMs);
    if (!admit(request, lock, /*changesState=*/false)) return;
    request->send(200, "application/json", buildSecurityJson());
  });

  server_.on("/api/alarm/snooze", HTTP_POST, [this](AsyncWebServerRequest *request) {
    StateLock lock(NetConfig::RouteLockTimeoutMs);
    if (!admit(request, lock, /*changesState=*/true)) return;
    DateTime now;
    if (currentTime(now)) alarms_.snooze(now);
    sendOk(request);
  });

  server_.on("/api/alarm/dismiss", HTTP_POST, [this](AsyncWebServerRequest *request) {
    StateLock lock(NetConfig::RouteLockTimeoutMs);
    if (!admit(request, lock, /*changesState=*/true)) return;
    alarms_.dismiss();
    sendOk(request);
  });

  auto *wifiHandler = new AsyncCallbackJsonWebHandler(
      "/api/wifi", [this](AsyncWebServerRequest *request, JsonVariant &json) {
        StateLock lock(NetConfig::RouteLockTimeoutMs);
        if (!admit(request, lock, /*changesState=*/true)) return;
        String ssid = json["ssid"] | "";
        String password = json["password"] | "";
        if (ssid.isEmpty()) {
          sendError(request, 400, "ssid required");
          return;
        }
        saveWifiCredentials(ssid, password);
        request->send(200, "application/json", "{\"ok\":true,\"restarting\":true}");
        restartPending_ = true;
        restartRequestedMs_ = millis();
      });
  wifiHandler->setMethod(HTTP_POST);
  server_.addHandler(wifiHandler);

  auto *securityHandler = new AsyncCallbackJsonWebHandler(
      "/api/security", [this](AsyncWebServerRequest *request, JsonVariant &json) {
        StateLock lock(NetConfig::RouteLockTimeoutMs);
        if (!admit(request, lock, /*changesState=*/true)) return;
        String username = json["username"] | "";
        String password = json["password"] | "";
        if (username.isEmpty() || password.isEmpty()) {
          sendError(request, 400, "username and password required");
          return;
        }
        saveAdminCredentials(username, password);
        sendOk(request);
      });
  securityHandler->setMethod(HTTP_POST);
  server_.addHandler(securityHandler);

  // Registered before the /api/alarms handler below, and it has to be: a
  // handler's path also matches everything underneath it, and handlers are
  // tried in registration order -- the other way round, /api/alarms took
  // this request, found no "index" in it and answered "invalid index".
  // Not under /api/alarm/... (that's the snooze-now action route above) or
  // folded into /api/alarms (that's per-alarm, index-addressed) -- this is
  // the one global snooze-length setting, same shape as /api/timezone.
  auto *snoozeMinutesHandler = new AsyncCallbackJsonWebHandler(
      "/api/alarms/snooze-minutes", [this](AsyncWebServerRequest *request, JsonVariant &json) {
        StateLock lock(NetConfig::RouteLockTimeoutMs);
        if (!admit(request, lock, /*changesState=*/true)) return;
        int minutes;
        if (!readInt(json["minutes"], AlarmConfig::MinSnoozeMinutes,
                     AlarmConfig::MaxSnoozeMinutes, minutes)) {
          sendError(request, 400, "minutes must be 1-60");
          return;
        }
        alarms_.setSnoozeMinutes((uint8_t)minutes);
        sendOk(request);
      });
  snoozeMinutesHandler->setMethod(HTTP_POST);
  server_.addHandler(snoozeMinutesHandler);

  auto *alarmHandler = new AsyncCallbackJsonWebHandler(
      "/api/alarms", [this](AsyncWebServerRequest *request, JsonVariant &json) {
        StateLock lock(NetConfig::RouteLockTimeoutMs);
        if (!admit(request, lock, /*changesState=*/true)) return;
        int index, hour, minute;
        if (!readInt(json["index"], 0, AlarmClock::count() - 1, index)) {
          sendError(request, 400, "invalid index");
          return;
        }
        // An emptied hour/minute box arrives as null. It used to be saved
        // as 07:00 without a word.
        if (!readInt(json["hour"], 0, 23, hour) || !readInt(json["minute"], 0, 59, minute)) {
          sendError(request, 400, "enter a valid time");
          return;
        }
        Alarm a;
        a.enabled = json["enabled"] | false;
        a.hour = (uint8_t)hour;
        a.minute = (uint8_t)minute;
        a.wakeSource = wakeSourceFromName(json["wakeSource"] | "radio");
        a.daysMask = 0;
        JsonArray days = json["days"];
        for (uint8_t i = 0; i < 7 && i < days.size(); i++) {
          if (days[i].as<bool>()) a.daysMask |= (1 << i);
        }
        if (a.enabled && a.daysMask == 0) {
          // An enabled alarm with no active days can never match
          // activeOn() in AlarmClock::update() -- it would silently sit
          // enabled forever and never actually ring.
          sendError(request, 400, "select at least one day");
          return;
        }
        alarms_.setAlarm((uint8_t)index, a);
        sendOk(request);
      });
  alarmHandler->setMethod(HTTP_POST);
  server_.addHandler(alarmHandler);

  auto *radioHandler = new AsyncCallbackJsonWebHandler(
      "/api/radio", [this](AsyncWebServerRequest *request, JsonVariant &json) {
        StateLock lock(NetConfig::RouteLockTimeoutMs);
        if (!admit(request, lock, /*changesState=*/true)) return;
        String action = json["action"] | "";
        JsonVariantConst valueField = json["value"];
        int value = valueField | 0;
        int checked = 0;
        const char *error = nullptr;

        if (action == "tune") {
          // tune() clamps to the band and snaps to the grid; clamp here
          // first so the value survives being narrowed to 16 bits.
          const RegionEntry &r = region_.current();
          radio_.tune((uint16_t)constrain(value, (int)r.fmBandStart, (int)r.fmBandEnd));
        } else if (action == "seekUp") {
          radio_.seekUp();
        } else if (action == "seekDown") {
          radio_.seekDown();
        } else if (action == "volume") {
          if (readInt(valueField, 0, 63, checked)) {
            radio_.setVolume((uint8_t)checked);
          } else {
            error = "volume must be 0-63";
          }
        } else if (action == "toggleMute") {
          radio_.setMuted(!radio_.muted());
        } else if (action == "recallPreset") {
          if (readInt(valueField, 0, radio_.presetCount() - 1, checked)) {
            radio_.recallPreset((uint8_t)checked);
          } else {
            error = "invalid preset";
          }
        } else if (action == "storePreset") {
          if (!readInt(valueField, 0, radio_.presetCount() - 1, checked)) {
            error = "invalid preset";
          } else if (!radio_.storeCurrentAsPreset((uint8_t)checked)) {
            // No tuner, or a seek still running -- see RadioTuner.
            error = "no station to store right now";
          }
        } else if (action == "sleepTimer") {
          if (value <= 0) {
            radio_.cancelSleepTimer();
          } else {
            radio_.setSleepTimer((uint16_t)min(value, (int)RadioConfig::MaxSleepTimerMinutes));
          }
        } else if (action == "setRegion") {
          if (!readInt(valueField, 0, RegionStore::count() - 1, checked)) {
            error = "invalid region";
          } else if (checked != region_.index()) {
            // Only on an actual change: applying a region power-cycles the
            // tuner, which is audible.
            region_.setIndex((uint8_t)checked);
            radio_.applyRegion();  // RegionStore itself doesn't touch hardware -- see RadioTuner.h
          }
        } else {
          error = "unknown action";
        }

        if (error) {
          sendError(request, 400, error);
        } else {
          sendOk(request);
        }
      });
  radioHandler->setMethod(HTTP_POST);
  server_.addHandler(radioHandler);

  auto *settingsHandler = new AsyncCallbackJsonWebHandler(
      "/api/settings", [this](AsyncWebServerRequest *request, JsonVariant &json) {
        StateLock lock(NetConfig::RouteLockTimeoutMs);
        if (!admit(request, lock, /*changesState=*/true)) return;
        if (applySettingsJson(json)) {
          sendOk(request);  // update() notices by itself if the timezone changed
        } else {
          sendError(request, 400, "invalid settings");
        }
      });
  settingsHandler->setMethod(HTTP_POST);
  server_.addHandler(settingsHandler);

  auto *timezoneHandler = new AsyncCallbackJsonWebHandler(
      "/api/timezone", [this](AsyncWebServerRequest *request, JsonVariant &json) {
        StateLock lock(NetConfig::RouteLockTimeoutMs);
        if (!admit(request, lock, /*changesState=*/true)) return;
        int index;
        if (!readInt(json["index"], 0, TimezoneStore::count() - 1, index)) {
          sendError(request, 400, "invalid index");
          return;
        }
        // update() sees the selection change, re-applies the TZ rule and
        // re-checks the RTC against NTP.
        timezone_.setIndex((uint8_t)index);
        sendOk(request);
      });
  timezoneHandler->setMethod(HTTP_POST);
  server_.addHandler(timezoneHandler);

  auto *timeFormatHandler = new AsyncCallbackJsonWebHandler(
      "/api/timeformat", [this](AsyncWebServerRequest *request, JsonVariant &json) {
        StateLock lock(NetConfig::RouteLockTimeoutMs);
        if (!admit(request, lock, /*changesState=*/true)) return;
        bool is24Hour = json["is24Hour"] | true;
        // TimeFormatStore only exposes toggle() (matches MenuSystem's TFT
        // control, a plain flip) -- no dedicated setter, so only flip it
        // when the request actually changes the value.
        if (timeFormat_.is24Hour() != is24Hour) timeFormat_.toggle();
        sendOk(request);
      });
  timeFormatHandler->setMethod(HTTP_POST);
  server_.addHandler(timeFormatHandler);

  server_.onNotFound(
      [](AsyncWebServerRequest *request) { request->send(404, "text/plain", "Not found"); });
}

String WebDashboard::buildStatusJson() {
  // Combines what used to be five separate endpoints (status/security/
  // timezone/radio/alarms) into one -- the dashboard's periodic poll hit
  // all five every 2s, each one blocking on StateLock, which was enough
  // sustained contention with loop() to trip the async_tcp task's
  // watchdog and reboot the device. The individual endpoints still exist
  // (the page loads the timezone and region option lists from them once,
  // and uses /api/settings for export/import), just no longer polled.
  JsonDocument doc;
  doc["mode"] = apMode_ ? "ap" : "sta";
  doc["ip"] = apMode_ ? WiFi.softAPIP().toString() : WiFi.localIP().toString();
  if (!apMode_) doc["ssid"] = staSsid_;
  // During first-time setup the dashboard has no login (see requireAuth()),
  // so this is the chance to show the randomly-generated admin password
  // before the device joins a network where one is needed. Never after
  // that: the setup AP also comes back whenever the stored network can't be
  // reached, and it is open to anyone in range.
  if (setupMode()) {
    doc["dashboardUsername"] = adminUsername_;
    doc["dashboardPassword"] = adminPassword_;
  }
  DateTime now;
  if (currentTime(now)) {
    char buf[9];
    snprintf(buf, sizeof(buf), "%02d:%02d:%02d", now.hour(), now.minute(), now.second());
    doc["time"] = buf;
  }
  doc["alarmState"] = alarmStateName(alarms_.state());
  if (battery_ && battery_->available()) {
    doc["batteryPercent"] = battery_->percent();
    doc["batteryVoltage"] = battery_->voltage();
    doc["batteryLow"] = battery_->isLow();
  }

  JsonObject security = doc["security"].to<JsonObject>();
  security["username"] = adminUsername_;

  doc["timezoneIndex"] = timezone_.index();
  doc["timezoneLabel"] = timezone_.label();
  doc["is24HourFormat"] = timeFormat_.is24Hour();

  JsonObject radio = doc["radio"].to<JsonObject>();
  radio["frequency10kHz"] = radio_.frequency10kHz();
  radio["seeking"] = radio_.seeking();
  // The tune field's valid range -- Japan's band (76-95MHz) doesn't fit a
  // hardcoded 87.5-108 input.
  radio["bandStart10kHz"] = region_.current().fmBandStart;
  radio["bandEnd10kHz"] = region_.current().fmBandEnd;
  radio["volume"] = radio_.volume();
  radio["muted"] = radio_.muted();
  radio["stationName"] = radio_.stationName();
  radio["radioText"] = radio_.radioText();
  radio["sleepTimerMinutes"] = radio_.sleepTimerRemainingMinutes();
  radio["regionIndex"] = region_.index();
  JsonArray presets = radio["presets"].to<JsonArray>();
  for (uint8_t i = 0; i < radio_.presetCount(); i++) presets.add(radio_.preset(i));

  JsonObject alarmsObj = doc["alarms"].to<JsonObject>();
  alarmsObj["ringingIndex"] = alarms_.ringingAlarmIndex();
  alarmsObj["snoozeMinutes"] = alarms_.snoozeMinutes();
  JsonArray alarmsArr = alarmsObj["alarms"].to<JsonArray>();
  for (uint8_t i = 0; i < AlarmClock::count(); i++) {
    const Alarm &a = alarms_.alarm(i);
    JsonObject o = alarmsArr.add<JsonObject>();
    o["enabled"] = a.enabled;
    o["hour"] = a.hour;
    o["minute"] = a.minute;
    o["wakeSource"] = wakeSourceName(a.wakeSource);
    JsonArray days = o["days"].to<JsonArray>();
    for (uint8_t d = 0; d < 7; d++) days.add((bool)(a.daysMask & (1 << d)));
  }

  String out;
  serializeJson(doc, out);
  return out;
}

String WebDashboard::buildAlarmsJson() {
  JsonDocument doc;
  doc["state"] = alarmStateName(alarms_.state());
  doc["ringingIndex"] = alarms_.ringingAlarmIndex();
  doc["snoozeMinutes"] = alarms_.snoozeMinutes();
  JsonArray arr = doc["alarms"].to<JsonArray>();
  for (uint8_t i = 0; i < AlarmClock::count(); i++) {
    const Alarm &a = alarms_.alarm(i);
    JsonObject o = arr.add<JsonObject>();
    o["enabled"] = a.enabled;
    o["hour"] = a.hour;
    o["minute"] = a.minute;
    o["wakeSource"] = wakeSourceName(a.wakeSource);
    JsonArray days = o["days"].to<JsonArray>();
    for (uint8_t d = 0; d < 7; d++) days.add((bool)(a.daysMask & (1 << d)));
  }
  String out;
  serializeJson(doc, out);
  return out;
}

String WebDashboard::buildRadioJson() {
  JsonDocument doc;
  doc["frequency10kHz"] = radio_.frequency10kHz();
  doc["volume"] = radio_.volume();
  doc["muted"] = radio_.muted();
  doc["rssi"] = radio_.rssi();
  doc["stationName"] = radio_.stationName();
  doc["radioText"] = radio_.radioText();
  doc["sleepTimerMinutes"] = radio_.sleepTimerRemainingMinutes();
  doc["regionIndex"] = region_.index();
  doc["regionLabel"] = region_.current().label;
  JsonArray regionOptions = doc["regionOptions"].to<JsonArray>();
  for (uint8_t i = 0; i < RegionStore::count(); i++) {
    regionOptions.add(RegionStore::entry(i).label);
  }
  JsonArray presets = doc["presets"].to<JsonArray>();
  for (uint8_t i = 0; i < radio_.presetCount(); i++) presets.add(radio_.preset(i));
  String out;
  serializeJson(doc, out);
  return out;
}

String WebDashboard::buildSettingsJson() {
  JsonDocument doc;
  doc["snoozeMinutes"] = alarms_.snoozeMinutes();
  doc["timezoneIndex"] = timezone_.index();
  doc["is24HourFormat"] = timeFormat_.is24Hour();
  doc["regionIndex"] = region_.index();
  JsonArray alarmsArr = doc["alarms"].to<JsonArray>();
  for (uint8_t i = 0; i < AlarmClock::count(); i++) {
    const Alarm &a = alarms_.alarm(i);
    JsonObject o = alarmsArr.add<JsonObject>();
    o["enabled"] = a.enabled;
    o["hour"] = a.hour;
    o["minute"] = a.minute;
    o["daysMask"] = a.daysMask;
    o["wakeSource"] = wakeSourceName(a.wakeSource);
  }
  JsonObject radioObj = doc["radio"].to<JsonObject>();
  radioObj["volume"] = radio_.volume();
  radioObj["muted"] = radio_.muted();
  JsonArray presets = radioObj["presets"].to<JsonArray>();
  for (uint8_t i = 0; i < radio_.presetCount(); i++) presets.add(radio_.preset(i));
  String out;
  serializeJson(doc, out);
  return out;
}

String WebDashboard::buildTimezoneJson() {
  JsonDocument doc;
  doc["index"] = timezone_.index();
  doc["label"] = timezone_.label();
  JsonArray options = doc["options"].to<JsonArray>();
  for (uint8_t i = 0; i < TimezoneStore::count(); i++) {
    options.add(TimezoneStore::entry(i).label);
  }
  String out;
  serializeJson(doc, out);
  return out;
}

String WebDashboard::buildSecurityJson() {
  JsonDocument doc;
  doc["username"] = adminUsername_;
  String out;
  serializeJson(doc, out);
  return out;
}

bool WebDashboard::applySettingsJson(JsonVariantConst doc) {
  JsonArrayConst alarmsArr = doc["alarms"];
  if (alarmsArr.isNull()) return false;

  Alarm defaults;
  for (uint8_t i = 0; i < AlarmClock::count() && i < alarmsArr.size(); i++) {
    JsonObjectConst o = alarmsArr[i];
    Alarm a;
    a.enabled = o["enabled"] | defaults.enabled;
    // Out-of-range numbers fall back to the default for that field, same
    // as a missing one -- a restore is best-effort.
    int field;
    a.hour = readInt(o["hour"], 0, 23, field) ? (uint8_t)field : defaults.hour;
    a.minute = readInt(o["minute"], 0, 59, field) ? (uint8_t)field : defaults.minute;
    a.daysMask = readInt(o["daysMask"], 0, 0x7F, field) ? (uint8_t)field : defaults.daysMask;
    a.wakeSource = wakeSourceFromName(o["wakeSource"] | "radio");
    // An enabled alarm imported with no active days could never actually
    // ring (see the /api/alarms handler's own check on this) -- a settings
    // restore is best-effort, so rather than aborting the whole import over
    // one bad entry, just import it disabled.
    if (a.enabled && a.daysMask == 0) a.enabled = false;
    alarms_.setAlarm(i, a);
  }

  int number;
  if (readInt(doc["snoozeMinutes"], AlarmConfig::MinSnoozeMinutes, AlarmConfig::MaxSnoozeMinutes,
              number)) {
    alarms_.setSnoozeMinutes((uint8_t)number);
  }

  if (readInt(doc["timezoneIndex"], 0, TimezoneStore::count() - 1, number) &&
      number != timezone_.index()) {
    timezone_.setIndex((uint8_t)number);
  }

  if (!doc["is24HourFormat"].isNull()) {
    bool is24Hour = doc["is24HourFormat"];
    if (timeFormat_.is24Hour() != is24Hour) timeFormat_.toggle();
  }

  // Only on an actual change -- applying a region power-cycles the tuner.
  if (readInt(doc["regionIndex"], 0, RegionStore::count() - 1, number) &&
      number != region_.index()) {
    region_.setIndex((uint8_t)number);
    radio_.applyRegion();
  }

  JsonObjectConst radioObj = doc["radio"];
  if (!radioObj.isNull()) {
    if (readInt(radioObj["volume"], 0, 63, number)) radio_.setVolume((uint8_t)number);
    if (!radioObj["muted"].isNull()) radio_.setMuted(radioObj["muted"]);
    JsonArrayConst presets = radioObj["presets"];
    for (uint8_t i = 0; i < radio_.presetCount() && i < presets.size(); i++) {
      // storePreset() itself refuses a frequency outside the region's band
      // (the region, if the import changed it, is already applied above).
      if (readInt(presets[i], 0, 0xFFFF, number)) radio_.storePreset(i, (uint16_t)number);
    }
  }
  return true;
}

void WebDashboard::loadWifiCredentials(String &ssid, String &password) {
  Preferences prefs;
  prefs.begin(kWifiNamespace, true);
  ssid = prefs.getString(kSsidKey, "");
  password = prefs.getString(kPasswordKey, "");
  prefs.end();
}

void WebDashboard::saveWifiCredentials(const String &ssid, const String &password) {
  Preferences prefs;
  prefs.begin(kWifiNamespace, false);
  prefs.putString(kSsidKey, ssid);
  prefs.putString(kPasswordKey, password);
  prefs.end();
}

void WebDashboard::loadOrCreateAdminCredentials() {
  Preferences prefs;
  prefs.begin(kAuthNamespace, false);
  adminUsername_ = prefs.getString(kAuthUserKey, "");
  adminPassword_ = prefs.getString(kAuthPassKey, "");
  if (adminUsername_.isEmpty() || adminPassword_.isEmpty()) {
    // First boot: generate a random-per-device default instead of shipping
    // the same fixed password on every unit. Uses the hardware RNG, not the
    // factory MAC -- the MAC is visible to anyone sniffing the setup AP's
    // beacon frames, which would defeat the point.
    adminUsername_ = NetConfig::DefaultAdminUsername;
    char buf[9];
    snprintf(buf, sizeof(buf), "%08X", (unsigned)esp_random());
    adminPassword_ = buf;
    prefs.putString(kAuthUserKey, adminUsername_);
    prefs.putString(kAuthPassKey, adminPassword_);
  }
  prefs.end();
  Serial.printf("Dashboard login: %s / %s (also on the TFT's WiFi screen in setup mode)\n",
                adminUsername_.c_str(), adminPassword_.c_str());
}

void WebDashboard::saveAdminCredentials(const String &username, const String &password) {
  adminUsername_ = username;
  adminPassword_ = password;
  Preferences prefs;
  prefs.begin(kAuthNamespace, false);
  prefs.putString(kAuthUserKey, adminUsername_);
  prefs.putString(kAuthPassKey, adminPassword_);
  prefs.end();
  ElegantOTA.setAuth(adminUsername_.c_str(), adminPassword_.c_str());
}

bool WebDashboard::setupMode() const { return apMode_ && staSsid_.isEmpty(); }

bool WebDashboard::requireAuth(AsyncWebServerRequest *request) const {
  // First-time setup -- on the setup AP with no network ever stored -- has
  // no login, the same as any open provisioning AP, and buildStatusJson()
  // shows the generated password there so it can be carried over.
  //
  // That used to apply to AP mode as a whole. But the setup AP also comes
  // back by itself whenever the stored network can't be joined at boot (a
  // router still restarting after the same power cut), and it has no
  // password: for as long as it was up, anyone in range could read the
  // admin password, repoint the device at another network, or use that
  // password to flash firmware. Once credentials are stored the login is
  // required in AP mode too; it is on the TFT's WiFi screen.
  if (setupMode()) return true;
  if (request->authenticate(adminUsername_.c_str(), adminPassword_.c_str())) return true;
  request->requestAuthentication();  // Digest challenge by default; Basic is accepted too
  return false;
}

bool WebDashboard::sameOrigin(AsyncWebServerRequest *request) const {
  // Browsers attach Origin to every cross-site POST, including a plain
  // auto-submitting form -- which, from a browser that has this dashboard's
  // login cached, would otherwise be enough to dismiss a ringing alarm from
  // any web page. A request with no Origin (curl, a script) isn't a browser
  // being steered and is left to the login check.
  if (!request->hasHeader("Origin")) return true;
  String origin = request->header("Origin");
  int schemeEnd = origin.indexOf("://");
  if (schemeEnd >= 0) origin = origin.substring(schemeEnd + 3);
  return origin.equalsIgnoreCase(request->host());
}

bool WebDashboard::admit(AsyncWebServerRequest *request, const StateLock &lock,
                         bool changesState) const {
  if (!lock.held()) {
    // loop() has held the state lock for longer than a request can wait.
    request->send(503, "application/json", "{\"ok\":false,\"error\":\"busy, try again\"}");
    return false;
  }
  if (changesState && !sameOrigin(request)) {
    request->send(403, "application/json", "{\"ok\":false,\"error\":\"cross-site request\"}");
    return false;
  }
  return requireAuth(request);
}
