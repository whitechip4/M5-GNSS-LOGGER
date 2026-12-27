#include "config.h"
#include ".env.h"
#include <Preferences.h>
#include <string.h>

// ============================================================================
// Timezone Configuration
// ============================================================================
// タイムゾーンオフセット（時間単位）
// NVSに保存値があれば起動時にloadTimezoneFromNvs()で上書きされる
// この値はNVS未保存時のフォールバック（デフォルト: JST=UTC+9）
int8_t timezoneOffsetHours = 9;

// NVSの名前空間とキー
static const char* kNvsNamespace = "gnss_logger";
static const char* kNvsKeyTimezone = "tz_offset";

// ============================================================================
// Application Configuration Namespace
// ============================================================================

/**
 * @brief アプリケーション全体の設定を管理する名前空間
 */
namespace AppConfig {

// WiFi設定（デフォルトは空文字列）
WIFI_CONFIG _wifiConfig = {"", ""};

// アップロード先の設定（デフォルトは空文字列）
UPLOAD_CONFIG _uploadConfig = {"", ""};

// ============================================================================
// Configuration Accessors
// ============================================================================

const WIFI_CONFIG* getWifiConfig() {
  return &_wifiConfig;
}

const UPLOAD_CONFIG* getUploadConfig() {
  return &_uploadConfig;
}

bool isWifiConfigured() {
  return strlen(_wifiConfig.ssid) > 0;
}

bool isUploadConfigured() {
  return strlen(_uploadConfig.host) > 0 && strlen(_uploadConfig.token) > 0;
}

int8_t getTimezoneOffset() {
  return timezoneOffsetHours;
}

void setTimezoneOffset(int8_t offsetHours) {
  if (offsetHours < TIMEZONE_OFFSET_MIN) {
    offsetHours = TIMEZONE_OFFSET_MIN;
  }
  if (offsetHours > TIMEZONE_OFFSET_MAX) {
    offsetHours = TIMEZONE_OFFSET_MAX;
  }
  timezoneOffsetHours = offsetHours;
}

void loadTimezoneFromNvs() {
  Preferences prefs;
  // 名前空間が未作成（一度も保存していない）場合はbeginが失敗し、デフォルト値を維持する
  if (prefs.begin(kNvsNamespace, true)) {
    setTimezoneOffset(prefs.getChar(kNvsKeyTimezone, timezoneOffsetHours));
    prefs.end();
  }
}

void saveTimezoneToNvs() {
  Preferences prefs;
  if (prefs.begin(kNvsNamespace, false)) {
    prefs.putChar(kNvsKeyTimezone, timezoneOffsetHours);
    prefs.end();
  }
}

// ============================================================================
// Configuration Loading from Preprocessor Macros
// ============================================================================

void loadConfig() {
  // Load settings from auto-generated .env.h
  // This file is generated from .env file during build
  // If .env.h doesn't exist, all settings remain as empty strings

#ifdef WIFI_SSID
  strncpy(_wifiConfig.ssid, WIFI_SSID, sizeof(_wifiConfig.ssid) - 1);
  _wifiConfig.ssid[sizeof(_wifiConfig.ssid) - 1] = '\0';
#endif

#ifdef WIFI_PASSWORD
  strncpy(_wifiConfig.password, WIFI_PASSWORD, sizeof(_wifiConfig.password) - 1);
  _wifiConfig.password[sizeof(_wifiConfig.password) - 1] = '\0';
#endif

#ifdef UPLOAD_HOST
  strncpy(_uploadConfig.host, UPLOAD_HOST, sizeof(_uploadConfig.host) - 1);
  _uploadConfig.host[sizeof(_uploadConfig.host) - 1] = '\0';
#endif

#ifdef UPLOAD_TOKEN
  strncpy(_uploadConfig.token, UPLOAD_TOKEN, sizeof(_uploadConfig.token) - 1);
  _uploadConfig.token[sizeof(_uploadConfig.token) - 1] = '\0';
#endif
}

}  // namespace AppConfig
