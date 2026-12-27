#include "upload_manager.h"
#include "config.h"
#include <time.h>
#include "util.h"

UploadManager::UploadManager(DisplayModule& display,
                             MyWiFiModule& wifi,
                             LogUploader& uploader,
                             StorageModule& storage)
    : _display(display)
    , _wifi(wifi)
    , _uploader(uploader)
    , _storage(storage) {
}

bool UploadManager::stopAndUpload(const GNSS_DATA& gnssData) {
  // WiFi設定があれば、指定SSIDを検索してアップロード
  if (!AppConfig::isWifiConfigured()) {
    debug_print("UPLOAD", " WiFi SSID not configured, skipping upload");
    _display.logMessage("Data saved to SD");
    debug_print("UPLOAD", " Data saved to SD card");
    delay(2000);
    return false;
  }

  const auto* wifiCfg = AppConfig::getWifiConfig();
  debug_print("UPLOAD", " WiFi SSID configured: %s", wifiCfg->ssid);
  _display.logMessage("Checking WiFi...");

  if (!_wifi.isSSIDAvailable(wifiCfg->ssid)) {
    _display.logMessage("WiFi not found");
    debug_print("UPLOAD", " WiFi network not found");
    delay(2000);
    return false;
  }

  if (!_connectWiFi(wifiCfg)) {
    return false;
  }

  // アップロード先の設定があればアップロード
  bool uploadSuccess = false;
  if (AppConfig::isUploadConfigured()) {
    uploadSuccess = _uploadQueuedFiles();
  } else {
    debug_print("UPLOAD", " Upload destination not configured, skipping upload");
  }

  // WiFi切断
  _wifi.disconnect();
  _display.logMessage("WiFi disconnected");
  delay(1000);

  _display.logMessage("Data saved to SD");
  debug_print("UPLOAD", " Data saved to SD card");
  delay(2000);

  return uploadSuccess;
}

bool UploadManager::_connectWiFi(const WIFI_CONFIG* wifiCfg) {
  _display.logMessage("WiFi found!");
  debug_print("UPLOAD", " WiFi network found, attempting connection...");
  delay(1000);

  // WiFiに接続
  _wifi.begin(wifiCfg->ssid, wifiCfg->password);
  if (!_wifi.connect(30000)) {
    return false;
  }

  debug_print("UPLOAD", " WiFi connected successfully");

  // NTPで時刻同期
  if (_syncTimeWithNTP()) {
    return true;
  }

  // NTP失敗時はGPS時刻を使用
  debug_print("UPLOAD", " NTP sync failed, using GPS time");
  return true;
}

bool UploadManager::_syncTimeWithNTP() {
  // タイムゾーンを0にしてシステム時刻をUTCにする
  configTime(0, 0, NTP_SERVER);

  _display.logMessage("Syncing NTP time...");
  debug_print("UPLOAD", " Syncing time with NTP server: %s", NTP_SERVER);

  // NTP同期を待機（最大10秒）
  int ntpTries = 0;
  time_t now = time(nullptr);
  while (now < 1000000000 && ntpTries < 20) {  // 2001年以降なら成功
    delay(500);
    now = time(nullptr);
    ntpTries++;

    // Progress indicator on LCD
    if (ntpTries % 4 == 0) {  // Every 2 seconds
      _display.logProgress(".");
    }
  }

  // NTP同期完了後に追加で5秒待つ（ESP32のNTP同期処理完了を待つ）
  _display.logMessage("Waiting...");
  delay(5000);

  if (now >= 1000000000) {
    struct tm timeinfo;
    gmtime_r(&now, &timeinfo);
    char timeStr[64];
    strftime(timeStr, sizeof(timeStr), "%Y-%m-%d %H:%M:%S UTC", &timeinfo);

    _display.logMessage("Time synced!");
    debug_print("UPLOAD", " NTP sync successful: %s", timeStr);
    delay(1000);
    return true;
  }

  // NTP失敗時のメッセージ
  _display.logMessage("NTP failed, using GPS time");
  debug_print("UPLOAD", " NTP sync failed, using GPS time");
  delay(1000);
  return false;
}

void UploadManager::_setGPSTime(const GNSS_DATA& gnssData) {
  // GPS時刻をシステム時刻に設定（フォールバック）
  // gnssDataはローカル時刻（UTC_TIME_OFFSET_HOURSが加算済み）
  // UTCに戻すために、タイムゾーンオフセットを引く
  struct tm gpsTime;
  gpsTime.tm_year = gnssData.year - 1900;
  gpsTime.tm_mon = gnssData.month - 1;
  gpsTime.tm_mday = gnssData.day;
  gpsTime.tm_hour = gnssData.hour - AppConfig::getTimezoneOffset();  // ローカル→UTC
  gpsTime.tm_min = gnssData.minute;
  gpsTime.tm_sec = gnssData.second;
  // システムタイムゾーンはUTC(0)なのでmktimeでOK
  time_t gpsTimeVal = mktime(&gpsTime);
  struct timeval tv = {gpsTimeVal, 0};
  settimeofday(&tv, nullptr);

  // ログ出力用に元のローカル時刻を復元
  gpsTime.tm_hour = gnssData.hour;
  char timeStr[64];
  strftime(timeStr, sizeof(timeStr), "%Y-%m-%d %H:%M:%S UTC", &gpsTime);
  debug_print("UPLOAD", " Using GPS time: %s", timeStr);
}

bool UploadManager::_uploadQueuedFiles() {
  _display.logMessage("Starting upload...");

  // キューを使ってアップロード
  char filename[128];
  int uploadedCount = 0;
  bool batchFailure = false;

  // キューから順番にアップロード（失敗時は中断）
  while (_storage.getNextFileToUpload(filename, sizeof(filename))) {
    debug_print("UPLOAD", " Uploading: %s", filename);

    // ファイル名を表示（basenameのみ）
    const char* basename = filename;
    if (basename[0] == '/') {
      basename++;  // 先頭の'/'をスキップ
    }

    // アップロード開始メッセージ
    char uploadMsg[144];
    snprintf(uploadMsg, sizeof(uploadMsg), "Uploading: %s...", basename);
    _display.logMessage(uploadMsg);

    const UploadResult result = _uploader.uploadFile(filename, AppConfig::getTimezoneOffset());
    if (result == UploadResult::kConflict) {
      // 再送しても成功しないため、後続のファイルを止めないよう送信待ちから外す（SDには残る）
      _storage.removeFileFromUploadList(filename);
      _display.logMessage("Already exists: kept on SD");
      debug_print("UPLOAD", " Already exists on the server: %s", filename);
    } else if (result == UploadResult::kStored) {
      // 成功したらキューから削除
      _storage.removeFileFromUploadList(filename);
      uploadedCount++;

      // 成功メッセージ（ファイル名付き）
      char successMsg[144];
      snprintf(successMsg, sizeof(successMsg), "Uploaded: %s", basename);
      _display.logMessage(successMsg);

      debug_print("UPLOAD", " Upload success: %s", filename);
      delay(500);
    } else {
      // 失敗したら中止
      char failMsg[144];
      snprintf(failMsg, sizeof(failMsg), "Upload failed: %s", basename);
      _display.logMessage(failMsg);

      batchFailure = true;
      break;
    }
  }

  // 結果メッセージ
  if (batchFailure) {
    _display.logMessage("Upload failed. Will retry later.");
    debug_print("UPLOAD", " Batch upload failed. Will retry on next startup.");
    return false;
  } else {
    char completeMsg[64];
    snprintf(completeMsg, sizeof(completeMsg), "Upload complete: %d files", uploadedCount);
    _display.logMessage(completeMsg);

    debug_print("UPLOAD", " Batch upload complete: %d files", uploadedCount);
    return true;
  }
}
