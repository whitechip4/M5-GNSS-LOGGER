#ifndef UPLOAD_GATE_H
#define UPLOAD_GATE_H

#include <stdint.h>

/**
 * @brief 記録がアップロードに値する長さに達したかを判定するクラス
 *
 * 有効な位置は1秒に1件書き込まれるため、件数を有効な記録の秒数とみなす。
 * 室内での動作確認などで作られた、位置がほとんど無いファイルを送らないために使う。
 */
class UploadGate {
public:
  explicit UploadGate(uint16_t minValidSeconds)
      : _minValidSeconds(minValidSeconds) {
  }

  /** @brief 有効な位置を1件書き込めたときに呼ぶ */
  void onValidSample() {
    if (_validSeconds < _minValidSeconds) {
      _validSeconds++;
    }
  }

  /** @brief 必要な長さに達していて、まだ送信待ちに登録していなければtrue */
  bool shouldQueue() const {
    return !_queued && _validSeconds >= _minValidSeconds;
  }

  /** @brief 送信待ちへの登録に成功したときに呼ぶ */
  void markQueued() {
    _queued = true;
  }

  bool isQueued() const {
    return _queued;
  }

private:
  uint16_t _minValidSeconds;
  uint16_t _validSeconds = 0;
  bool _queued = false;
};

#endif  // UPLOAD_GATE_H
