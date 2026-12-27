#ifndef CONFIG_H
#define CONFIG_H

#include <stdint.h>
#include <stdbool.h>

/**
 * @brief GNSSデータ構造体
 */
typedef struct {
  uint8_t siv;  // sattellites number in view
  int32_t latRaw;
  int32_t lngRaw;
  double lat;  // doubleはM5Stack Core2では32bit...
  double lng;

  double alt;  // [m]
  float vel;   // [km/h]

  bool dateValid;
  uint16_t year;
  uint16_t month;
  uint16_t day;

  bool timeValid;
  uint16_t hour;
  uint16_t minute;
  uint16_t second;
  uint16_t millisecond;

  uint8_t fixType;  // 0=no fix, 1=dead reckoning, 2=2D, 3=3D, 4=GNSS, 5=Time fix
  float hdop;
  float pdop;

  float hacc;  // 水平精度推定 [m] (u-blox hAcc)
  float vacc;  // 垂直精度推定 [m] (u-blox vAcc)

  bool isFixOk;

} GNSS_DATA;

/**
 * @brief GNSS thresholds
 */
#define GNSS_HDOP_THRESHOLD 6.0f
#define GNSS_MIN_SATELLITES 5
#define GNSS_RECOVERY_BUFFER_MS 5000
#define GNSS_POSITION_THRESHOLD 0.001f

// マルチパス（半屋内等）による位置飛び対策の閾値
// R2上の全34ファイル（2025-12〜2026-08）の実測解析に基づく。
// 詳細は cloud/pages-functions/gpx-converter/shared/track-cleaner.ts も参照
// hAccが閾値を超えた測位は受信機自身が信頼できないと推定しているため棄却する（ゆっくりドリフトの主対策）
#define GNSS_HACC_THRESHOLD_M 20.0f
// 想定最大移動速度。実測データで高速走行時に報告速度149km/hを確認しているため200とする
#define GNSS_MAX_SPEED_KMH 200.0f
// 水平ジャンプ判定の許容マージン（GNSSノイズ吸収用。10Hz評価なので小さくてよい）
#define GNSS_JUMP_MARGIN_M 20.0f
// 垂直方向の許容: |Δalt| <= マージン + 勾配 x 水平移動距離
// （時間項なし。静止中の高度沈降を経過時間で正当化しないため）
// 静止中の高度ノイズは屋外で±10m、半屋内で±60m程度。トンネル明け（水平4.2km/高度差570m=勾配0.14）は通す
#define GNSS_VERTICAL_MARGIN_M 80.0f
#define GNSS_MAX_GRADE 0.3f
// 30秒以上前の有効点と比較した持続的な垂直速度の上限 [m/s]（山岳道路でも2〜3m/s、発散時は8〜14m/s）
#define GNSS_MAX_VERTICAL_SPEED_MPS 5.0f
#define GNSS_SLOW_ANCHOR_AGE_MS 30000
// ジャンプ後の新しい位置を受け入れるまでに一貫した測位が継続すべき時間
#define GNSS_JUMP_REACCEPT_MS 10000

/**
 * @brief アップロード対象にする最短の記録時間 [秒]
 * 有効な位置の記録が合計でこの秒数に満たないファイルは、SDに残すだけで送信しない
 */
#define UPLOAD_MIN_VALID_SECONDS 60

/**
 * @brief バッテリー設定
 */
#define BATTERY_VOLTAGE_THRESHOLD 3.6f

/**
 * @brief タイムゾーンオフセット（時間単位）
 * 日本標準時: +9
 * 台湾時間: +8
 * NVS保存値があれば起動時に上書きされる（電源ON時ボタンA長押しで設定モード）
 */
extern int8_t timezoneOffsetHours;

// タイムゾーンオフセットの設定可能範囲（時間単位）
#define TIMEZONE_OFFSET_MIN -12
#define TIMEZONE_OFFSET_MAX 14

/**
 * @brief NTPサーバー設定
 */
#define NTP_SERVER "amazon.pool.ntp.org"  // AWS公開NTP
#define NTP_TIMEOUT 10000                 // 10秒

// タイムゾーン（日本時間: UTC+9 = 9時間 = 32400秒）
#define TIMEZONE_OFFSET 32400

// ============================================================================
// Timing Constants (milliseconds)
// ============================================================================
// Display update frequency (Hz)
// Recommended: 1-5 Hz for GNSS logger
#define DISPLAY_UPDATE_INTERVAL_HZ 1

// Display update interval in milliseconds (calculated from Hz)
#define DELAY_DISPLAY_UPDATE_MS (1000 / DISPLAY_UPDATE_INTERVAL_HZ)
#define DELAY_BUTTON_POLL_MS 50
// 起動時のタイムゾーン設定モード入場判定でボタンAを監視する時間
#define BOOT_BUTTON_CHECK_MS 2000
#define DELAY_GNSS_STABILITY_CHECK_MS 500
#define DELAY_WIFI_PROGRESS_MS 500
#define DELAY_NTP_RETRY_MS 500
#define DELAY_GENERAL_TIMING_MS 1000
#define DELAY_UPLOAD_MESSAGE_MS 2000
#define DELAY_GNSS_INIT_MS 5000
#define DELAY_NTP_SYNC_MS 5000
#define DELAY_SD_ERROR_DISPLAY_MS 10000
#define DELAY_CONFIRM_TIMEOUT_MS 10000
// タイムゾーン設定モードの無操作タイムアウト（保存せず通常起動に戻る）
#define DELAY_TIMEZONE_SETTING_TIMEOUT_MS 15000
#define DELAY_WIFI_CONNECT_TIMEOUT_MS 30000
#define WIFI_CONNECTION_CHECK_INTERVAL_MS 5000

// ============================================================================
// Buffer Sizes
// ============================================================================
#define BUFFER_FILENAME_MAX 64
#define BUFFER_FILENAME_RAW_MAX 128
#define BUFFER_TIME_STR 64
#define BUFFER_SAT_STR 32
#define BUFFER_REMOTE_KEY_MAX 256

// ============================================================================
// Loop Intervals
// ============================================================================
#define LOOP_INTERVAL_MS 100
#define LOOP_INTERVAL_VIBRATION_MS 1

/**
 * @brief 表示モード
 */
typedef enum {
  DISPLAY_MODE_DETAIL = 0,
  DISPLAY_MODE_SIMPLE = 1,
  DISPLAY_MODE_LOG = 2
} DISPLAY_MODE;

// ============================================================================
// WiFi Configuration
// ============================================================================

/**
 * @brief WiFi設定構造体
 */
typedef struct {
  char ssid[64];
  char password[64];
} WIFI_CONFIG;

// ============================================================================
// R2 Configuration
// ============================================================================

/**
 * @brief R2設定構造体
 */
typedef struct {
  char accountId[64];
  char bucketName[64];
  char accessKey[128];
  char secretKey[128];
  char region[32];
} R2_CONFIG;

// ============================================================================
// Application Configuration Namespace
// ============================================================================

/**
 * @brief アプリケーション全体の設定を管理する名前空間
 */
namespace AppConfig {

/**
 * @brief WiFi設定を取得
 * @return WiFi設定構造体へのポインタ
 */
const WIFI_CONFIG* getWifiConfig();

/**
 * @brief R2設定を取得
 * @return R2設定構造体へのポインタ
 */
const R2_CONFIG* getR2Config();

/**
 * @brief 設定を.env.hのプリプロセッサマクロから読み込む
 *
 * この関数はsetup()内で呼び出し、.env.hで定義された
 * WIFI_SSID, R2_ACCOUNT_IDなどのマクロから実行時設定にコピーします
 *
 * .env.hファイルが存在しない場合、各設定は空文字列のままです
 */
void loadConfig();

/**
 * @brief WiFi SSIDが設定されているか確認
 * @return 設定されている場合true
 */
bool isWifiConfigured();

/**
 * @brief R2設定がされているか確認
 * @return 設定されている場合true
 */
bool isR2Configured();

/**
 * @brief タイムゾーンオフセットを取得（時間単位）
 * @return タイムゾーンオフセット（例: JST=+9, UTC+0）
 */
int8_t getTimezoneOffset();

/**
 * @brief タイムゾーンオフセットを設定（時間単位）
 * @param offsetHours タイムゾーンオフセット（TIMEZONE_OFFSET_MIN〜MAXにクランプされる）
 */
void setTimezoneOffset(int8_t offsetHours);

/**
 * @brief NVSに保存されたタイムゾーンオフセットを読み込む
 *
 * 保存値があればtimezoneOffsetHoursを上書きし、
 * 無ければコンパイル時のデフォルト値のまま維持する
 */
void loadTimezoneFromNvs();

/**
 * @brief 現在のタイムゾーンオフセットをNVSに保存する
 *
 * 保存値は次回起動以降のloadTimezoneFromNvs()で復元される
 */
void saveTimezoneToNvs();

// 内部実装用（config.cppで定義）
extern WIFI_CONFIG _wifiConfig;
extern R2_CONFIG _r2Config;

}  // namespace AppConfig

#endif  // CONFIG_H
