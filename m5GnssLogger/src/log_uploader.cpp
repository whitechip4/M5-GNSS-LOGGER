#include "log_uploader.h"

#include <HTTPClient.h>
#include <SD.h>
#include <WiFiClientSecure.h>

#include "config.h"
#include "display.h"
#include "root_ca.h"
#include "util.h"
#include "version.h"

// Global display module instance (declared in main.cpp)
extern DisplayModule displayModule;

UploadResult LogUploader::uploadFile(const char* localFilePath, int8_t timezoneOffset) {
  File file = SD.open(localFilePath, FILE_READ);
  if (!file) {
    displayModule.logMessage("File not found");
    debug_print("UPLOADER", " File not found: %s", localFilePath);
    return UploadResult::kFailed;
  }

  const size_t fileSize = file.size();
  debug_print("UPLOADER", " %s: %u bytes", localFilePath, fileSize);
  if (fileSize == 0) {
    displayModule.logMessage("Empty file");
    file.close();
    return UploadResult::kFailed;
  }

  const UPLOAD_CONFIG* config = AppConfig::getUploadConfig();

  WiFiClientSecure client;
  client.setCACert(ROOT_CA);

  HTTPClient http;
  // localFilePathは先頭に'/'を含む
  http.begin(client, config->host, 443, String("/upload") + localFilePath, true);
  http.addHeader("Content-Type", "text/csv");
  http.addHeader("Authorization", String("Bearer ") + config->token);
  http.addHeader("X-Firmware", FIRMWARE_VERSION_FULL);
  http.addHeader("X-Timezone", String(timezoneOffset));

  displayModule.logMessage("Uploading...");
  const int httpCode = http.sendRequest("PUT", &file, fileSize);
  debug_print("UPLOADER", " HTTP response code: %d", httpCode);

  http.end();
  file.close();
  delay(1000);

  if (httpCode == HTTP_CODE_OK) {
    displayModule.logMessage("Upload successful!");
    return UploadResult::kStored;
  }
  if (httpCode == HTTP_CODE_CONFLICT) {
    return UploadResult::kConflict;
  }
  displayModule.logMessage("Upload failed");
  return UploadResult::kFailed;
}
