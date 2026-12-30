#pragma once

#include <ESPAsyncWebServer.h>
#include <RTClib.h>

#include "AlarmClock.h"
#include "BatteryMonitor.h"
#include "Config.h"
#include "RadioTuner.h"
#include "RegionStore.h"
#include "TimeFormatStore.h"
#include "TimezoneStore.h"

class StateLock;

// Hosts the setup/status web dashboard: AP-mode WiFi provisioning on first
// boot, then a normal dashboard reachable at NetConfig::MdnsHostname +
// ".local" once the device has joined the home network. rtc/battery may be
// null (features degrade gracefully).
//
// Once on the home network it also keeps the RTC in step with NTP (see
// NetConfig's NTP constants for how: SNTP maintains the ESP's own clock in
// the background, and the RTC is compared against its local-time view --
// timezone's currently-selected POSIX TZ string, DST included -- every few
// seconds and nudged only when they disagree) and exposes an OTA
// firmware-update page at /update via ElegantOTA.
//
// Login: during first-time setup -- on the setup AP, with no network stored
// yet -- the dashboard requires no login (same as any open provisioning AP:
// you need to be near the device to join it), and shows the
// randomly-generated default password right on the page so it can be
// carried over. From then on every route (dashboard page, JSON API, and
// always /update regardless of mode) requires HTTP authentication against
// the stored admin credentials (the server challenges with Digest and also
// accepts Basic) -- including when the setup AP comes back because the
// stored network couldn't be joined. See requireAuth().
class WebDashboard {
 public:
  WebDashboard(AlarmClock &alarms, RadioTuner &radio, RTC_DS3231 *rtc, BatteryMonitor *battery,
               TimezoneStore &timezone, RegionStore &region, TimeFormatStore &timeFormat);

  void begin();
  // rtc is constructed and wired up before rtc->begin() is ever called
  // (it's a global, initialized before setup() runs), so the constructor
  // can't know yet whether the hardware actually responded -- call this
  // once setup() finds out, same as MenuSystem::setRtcAvailable().
  void setRtcAvailable(bool available) { rtcAvailable_ = available; }
  // Call every loop iteration: services a queued restart after a WiFi
  // credential change, retries the WiFi link (STA reconnect, or the
  // AP-mode retry of stored credentials), and keeps the RTC in step with
  // NTP. Everything in here is non-blocking -- the server itself runs on
  // its own task and doesn't need ticking.
  void update();

  // Short human-readable summary for the on-device WiFi info screen.
  String statusLine() const;

  // True once joined to the home network (STA mode); false while still on
  // the open setup AP, where there's no real internet uplink to sync
  // against. What greys out the menu's Sync Now row.
  bool isOnline() const { return !apMode_; }

  // True once the RTC has been checked against a fresh NTP time at least
  // once this boot (and corrected if it was off) -- what main.cpp needs to
  // gate the RDS Clock Time fallback sync ("NTP unavailable or hasn't
  // synced yet"). Stays false with no RTC. Never reset back to false: a
  // later WiFi outage shouldn't re-arm the RDS fallback when the RTC is
  // already NTP-accurate from before it.
  bool hasSyncedFromNtpSuccessfully() const { return ntpSyncSucceededOnce_; }

  // Asks for the RTC to be re-checked against NTP on the next update()
  // (also re-applies the timezone). Normally unnecessary -- the check runs
  // every NtpCheckIntervalMs on its own, and update() notices a timezone
  // change by itself -- but MenuSystem's Date & Time screen offers a manual
  // "Sync Now". Non-blocking.
  void requestNtpSync() { ntpSyncRequested_ = true; }

  // Current local time straight from the ESP's SNTP-maintained clock, for
  // callers with no working RTC (main.cpp falls back to this for the alarm
  // schedule and the 7-segment when rtc.begin() failed). False -- and out
  // untouched -- unless SNTP has heard from a server within NtpFreshnessMs.
  bool ntpLocalTime(DateTime &out) const;

 private:
  bool connectStation(const String &ssid, const String &password);
  void startAccessPoint();
  // The STA link is up (at boot, or after an AP-mode retry finally joined):
  // drop the AP, start mDNS, start SNTP.
  void becomeStation();
  // (Re)starts SNTP against NtpServer and hands libc the current
  // timezone's TZ rule -- the only place that rule is applied.
  void startSntp();
  // The periodic RTC-vs-NTP comparison -- see NetConfig's NTP constants.
  void reconcileRtcWithNtp();
  // The RTC if there is one, else ntpLocalTime(); false if neither.
  bool currentTime(DateTime &out) const;
  void registerRoutes();
  String buildStatusJson();
  String buildAlarmsJson();
  String buildRadioJson();
  String buildSettingsJson();
  String buildTimezoneJson();
  String buildSecurityJson();
  bool applySettingsJson(JsonVariantConst doc);
  static void loadWifiCredentials(String &ssid, String &password);
  static void saveWifiCredentials(const String &ssid, const String &password);
  void loadOrCreateAdminCredentials();
  void saveAdminCredentials(const String &username, const String &password);
  // First-time setup: on the setup AP with no network ever stored. The one
  // situation with no login.
  bool setupMode() const;
  // Returns true (and lets the caller proceed) if authenticated or in
  // setupMode(); otherwise sends a 401 challenge and returns false.
  bool requireAuth(AsyncWebServerRequest *request) const;
  // False for a browser request that came from some other site's page.
  bool sameOrigin(AsyncWebServerRequest *request) const;
  // What every route handler starts with, after taking the state lock:
  // 503 if the lock couldn't be had in time, 403 for a cross-site request
  // to a route that changes something, else requireAuth(). When this
  // returns false a reply has already been sent -- return immediately.
  bool admit(AsyncWebServerRequest *request, const StateLock &lock, bool changesState) const;

  AsyncWebServer server_{80};
  AlarmClock &alarms_;
  RadioTuner &radio_;
  RTC_DS3231 *rtc_;
  bool rtcAvailable_ = true;
  BatteryMonitor *battery_;
  TimezoneStore &timezone_;
  RegionStore &region_;
  TimeFormatStore &timeFormat_;

  bool apMode_ = true;
  String staSsid_;      // stored credentials, empty if none (loaded at begin())
  String staPassword_;
  String adminUsername_;
  String adminPassword_;
  bool restartPending_ = false;
  uint32_t restartRequestedMs_ = 0;
  bool ntpSyncSucceededOnce_ = false;
  bool ntpSyncRequested_ = false;
  // The timezone selection libc was last given (see startSntp()); 0xFF =
  // none yet. update() compares it against the live selection.
  uint8_t appliedTimezoneIndex_ = 0xFF;
  uint32_t lastNtpCheckMs_ = 0;
  uint32_t lastWifiReconnectMs_ = 0;
  // AP mode with stored credentials: a non-blocking WiFi.begin() is in
  // flight alongside the AP (WIFI_AP_STA); update() watches for it to land.
  bool staRetryInFlight_ = false;
  uint32_t lastStaRetryMs_ = 0;
};
