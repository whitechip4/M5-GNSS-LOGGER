#ifndef LOG_UPLOADER_H
#define LOG_UPLOADER_H

#include <Arduino.h>

/**
 * @brief 記録ファイルの送信結果
 */
enum class UploadResult {
  kStored,  // 保存された（再送で、すでに同じものがあった場合を含む）
  kConflict,  // 同名で内容の異なるファイルがすでにある（再送しても成功しない）
  kFailed,  // 失敗（次回再送する）
};

/**
 * @brief 受付Worker（cloud/workers/log-uploader）へ記録ファイルを送るクラス
 *
 * 本体が持つのは「新しいファイルを追加する」ことしかできないトークンのみ。
 * R2の鍵は持たないため、本体から取り出されても過去の記録は読めない。
 */
class LogUploader {
public:
  /**
   * @brief ファイルをストリーミングで送信する
   * @param localFilePath SDカード上のファイルパス（例: "/gnss_csv_data_20250115_143000.csv"）
   * @param timezoneOffset 記録に使ったタイムゾーンオフセット（時間単位）
   * @return 送信結果
   */
  UploadResult uploadFile(const char* localFilePath, int8_t timezoneOffset);
};

#endif  // LOG_UPLOADER_H
