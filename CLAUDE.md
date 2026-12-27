# CLAUDE.md

このファイルは、このリポジトリでコードを操作する際にClaude Code（claude.ai/code）へのガイダンスを提供します。

## Claude Code使用時の重要な指示

- **回答言語**: 必ず日本語で回答すること
- **出力スタイル**: Explanatory（説明的）モードを使用
  - 実行する操作の理由を明確に説明
  - コードの変更内容を詳細に解説
  - 各ステップの目的と結果を記述
  - m5GnssLoggerの場合はビルドが出来ることを確認
  - cloudフォルダ内の変更の場合は変更したフォルダのデプロイが出来ることを確認すること。

## プロジェクト概要

* M5スタックでGNSSデータをCSVで記録し、受付Worker経由でCloudflareのR2にCSVデータをアップロードする。
* アップロードされたR2のCSVデータをPages FunctionsでGPXに変換する
* Pages Functionsの変換は、Scheduler WorkerによってCronで定期的にトリガ、またはHttpアクセスによってトリガされる。

M5-GNSS-LOGGERは、4つの主要コンポーネントからなるGNSS（GPS）ロギングシステムです：
1. **M5Stack Core2ファームウェア** ([m5GnssLogger/](m5GnssLogger/)) - GPSデータを取得しCloudflare R2にアップロード
2. **Cloudflare Pages Functions** ([cloud/pages-functions/gpx-converter/](cloud/pages-functions/gpx-converter/)) - R2にあるCSVをGPX形式に変換しR2に出力する
3. **Cloudflare Scheduler Worker** ([cloud/workers/gpx-converte-scheduler/](cloud/workers/gpx-converter-scheduler/)) - 2.のPages Functionsを定期的または手動でトリガする
4. **Cloudflare Log Uploader Worker** ([cloud/workers/log-uploader/](cloud/workers/log-uploader/)) - 1.からCSVを受け取りR2に保存する（追加専用）

**データフロー**: M5StackがGNSSデータを取得 → SDカードに保存 → 対象WiFi検出時にLog Uploader Worker経由でR2にアップロード → Workerが自動的にトリガー → FunctionsがCSVをGPXに変換


## コーディング規則

* 基本的にGoogle Style Guides に従う事

### M5Stackファームウェア (PlatformIO)

#### 各種コマンド

```bash
cd m5GnssLogger

# 依存関係をインストール
pio pkg install

# ビルド
pio run --environment m5stack-core2

# アップロード
pio run --target upload --environment m5stack-core2

# シリアル出力をモニター（デバッグ用）
pio device monitor
```

### Cloudflare Scheduler Worker

```bash
cd cloud/workers/gpx-converter-scheduler

# 依存関係をインストール
npm install

# Cloudflareにデプロイ
bash deploy.sh

```

### Cloudflare Pages Functions

```bash
cd cloud/pages-functions/gpx-converter

# Cloudflareにデプロイ
bash deploy.sh

```

### コードフォーマット（C++）

```bash
# リポジトリルートから - フォーマットチェック（読み取り専用、CI用）
docker build -t clang-format-check ./tools
docker run --rm -e DRY_RUN=true -v "$(pwd):/workspace" clang-format-check

# ファイルをフォーマット（その場で修正）
docker run --rm -v "$(pwd):/workspace" clang-format-check
```

フォーマットは、main/masterブランチへのpush/PR時にGitHub Actionsで強制適用されます。プロジェクトルートの[`.clang-format`](.clang-format)を使用（Googleベースのスタイル、2スペースインデント、100文字行制限）。

### コードフォーマット（TypeScript）

```bash
# リポジトリルートから - フォーマットチェック（読み取り専用、CI用）
npm run format:check

# ファイルをフォーマット（その場で修正）
npm run format

# 各プロジェクトで個別にフォーマット
cd cloud/workers/gpx-converter-scheduler
npm run format

cd ../../pages-functions/gpx-converter
npm run format
```

フォーマットは、main/masterブランチへのpush/PR時にGitHub Actionsで強制適用されます。プロジェクトルートの[`biome.json`](biome.json)を使用（Google TypeScript Style Guide準拠、2スペースインデント、100文字行制限）。

## アーキテクチャ

### M5Stackファームウェアソースコード ([m5GnssLogger/src/](m5GnssLogger/src/))

| モジュール | ヘッダー | ソース | 目的 |
|--------|--------|---------|---------|
| GNSS | [gnss.h](m5GnssLogger/include/gnss.h) | [gnss.cpp](m5GnssLogger/src/gnss.cpp) | GPSデータ取得（u-bloxライブラリ）、データフィルタリング |
| Display | [display.h](m5GnssLogger/include/display.h) | [display.cpp](m5GnssLogger/src/display.cpp) | 画面描画（LovyanGFX）、ダブルバッファリング |
| Storage | [storage.h](m5GnssLogger/include/storage.h) | [storage.cpp](m5GnssLogger/src/storage.cpp) | SDカードへのCSV書き込み、ファイル名生成 |
| WiFi | [my_wifi.h](m5GnssLogger/include/my_wifi.h) | [my_wifi.cpp](m5GnssLogger/src/my_wifi.cpp) | WiFi接続管理、SSID検出 |
| Log Uploader | [log_uploader.h](m5GnssLogger/include/log_uploader.h) | [log_uploader.cpp](m5GnssLogger/src/log_uploader.cpp) | 受付Workerへのアップロード（証明書検証あり） |
| Upload Manager | [upload_manager.h](m5GnssLogger/include/upload_manager.h) | [upload_manager.cpp](m5GnssLogger/src/upload_manager.cpp) | WiFi接続とアップロードの統合管理 |

**主要な型**: [`GNSS_DATA`](m5GnssLogger/include/config.h:10)構造体は、全てのGNSS読み取り値（緯度/経度/高度/速度/時刻/fix品質）を含みます。

**環境設定**: `include/.env.h`ファイルから設定を読み込みます（gitignore対象）。テンプレートは[`.env.example.h`](m5GnssLogger/include/env.example.h)を参照。

**アップロード対象の条件**: 有効な位置の記録が合計 `UPLOAD_MIN_VALID_SECONDS`（60秒、[`include/config.h`](m5GnssLogger/include/config.h)）に達した時点で、初めて送信待ち（SDの `/unuploaded.txt`）に登録する（[`include/upload_gate.h`](m5GnssLogger/include/upload_gate.h)）。満たないファイルはSDに残るだけで送信されない。

**バージョン情報**: [`include/version.h`](m5GnssLogger/include/version.h) の `FIRMWARE_VERSION` をリリース時に手動で上げる。git リビジョンとビルド日は [`tools/version.py`](m5GnssLogger/tools/version.py)（PlatformIO の extra_scripts）がビルド時に注入し、起動ログ・詳細表示・R2 のメタデータ `firmware` に `1.1.0+d7160f2` の形式で出る。未コミット変更ありでビルドすると `-dirty` が付くので、実機に焼く前にコミットすること。

### Cloudflare Scheduler Worker ([cloud/workers/gpx-converter-scheduler/src/scheduler.ts](cloud/workers/gpx-converter-scheduler/src/scheduler.ts))

- **トリガー方式**:
  - Cronトリガー: 毎時0分に自動実行（`"0 * * * *"`）
  - HTTPトリガー: `POST /trigger` で手動実行可能
- **機能**: Pages FunctionsのGPX変換エンドポイントを呼び出し
- **環境変数**: `PAGES_FUNCTION_URL` でPages FunctionsのURLを指定

### Cloudflare Log Uploader Worker ([cloud/workers/log-uploader/src/uploader.ts](cloud/workers/log-uploader/src/uploader.ts))

- **エンドポイント**: `PUT /upload/gnss_csv_data_YYYYMMDD_HHMMSS.csv` のみ。`gnss-data/YYYYMMDD/` に保存し、`X-Timezone` / `X-Firmware` を customMetadata に記録する
- **認証**: `Authorization: Bearer <UPLOAD_TOKEN>`。未設定なら常に拒否
- **追加専用**: 本体の紛失に備え、読み出し・一覧・削除は用意せず、既存ファイルも上書きしない。**R2の鍵を本体に持たせないこと**
- **再送**: 同じ大きさのファイルが保存済みなら200、異なる場合は409（本体は送信待ちから外し、SDに残す）
- **デプロイ**: `cloud/workers/log-uploader/deploy.sh`（Node.js 22以上）

### Cloudflare Pages Functions ([cloud/pages-functions/gpx-converter/functions/gpx-converter.ts](cloud/pages-functions/gpx-converter/functions/gpx-converter.ts))

- **トリガー**: Scheduler WorkerからのHTTPリクエスト、または直接HTTPアクセス
- **R2バインディング**: `BUCKET` 経由でR2バケットにアクセス
- **機能**:
  - `gnss-data/YYYYMMDD/` ディレクトリをスキャン
  - 位置飛び（マルチパス発散・屋内ドリフト）の除去と異常標高の補正（[shared/track-cleaner.ts](cloud/pages-functions/gpx-converter/shared/track-cleaner.ts)）
  - CSVファイルをGPX 1.1形式に変換（`<trk><desc>` に入力点数・除去点数・標高補正点数を記録）
  - 4MB超のファイルは自動分割（Google My Maps対応）
  - 出力先: `gnss-data/YYYYMMDD/gpx/filename.gpx`（YYYYMMDD はCSVが置かれているディレクトリの日付。ファイル名の日付ではない）
  - 変換ごとに索引 `gnss-data/index.json` を更新（[shared/track-index.ts](cloud/pages-functions/gpx-converter/shared/track-index.ts)）。始点座標から推定した国（[shared/country-lookup.ts](cloud/pages-functions/gpx-converter/shared/country-lookup.ts)、矩形判定）・開始/終了時刻(UTC)・距離・除去統計を持ち、ビューアの国別フィルタに使う
  - 生成済みGPXは customMetadata `generatorVersion` を持ち、`force` 再生成でも同バージョンかつ索引済みならスキップする。クリーナーや出力形式を変えたら `GPX_GENERATOR_VERSION` を上げること
- **クエリパラメータ**: `?force=1` で既存GPXを再生成、`?days=N` で `CONVERSION_DAYS` を一時上書き（0=全期間）、`?date=YYYYMMDD` で1日分だけ、`?limit=N` で1リクエストの変換数を制限（force時は既定5。全件を1回で回すとCPU時間超過でエラー1102になる。応答の `remaining` が0になるまで繰り返す）
- **共通処理**: [shared/gnss-utils.ts](cloud/pages-functions/gpx-converter/shared/gnss-utils.ts) に変換ロジックを記述

**バインディング**: R2バケットは `BUCKET` として [wrangler.toml](cloud/pages-functions/gpx-converter/wrangler.toml:6) でバインドされます。

## セキュリティ

機密ファイルをコミットしないでください。これらはgitignoreされています：
- `m5GnssLogger/.env` - WiFi認証情報、アップロード用トークンが含まれます
- `cloud/.config/.dev.vars` - Cloudflare認証情報が含まれます

代わりにテンプレートファイルを使用してください：
- `m5GnssLogger/.env.example`
- `cloud/.config/.dev.vars.example`

## ファイル命名規則

- **CSVファイル**: `gnss_csv_data_YYYYMMDD_HHMMSS.csv` （処理済みデータ）
- **CSV生ファイル**: `gnss_csv_data_YYYYMMDD_HHMMSS_raw.csv` （全GNSSメッセージ）
- **GPXファイル**: `gpx/`サブフォルダ内の同じ基本名に`.gpx`拡張子

## CSVデータフォーマット

### 処理済みデータ（通常CSV）
品質しきい値を満たしたフィルタリング済みGNSSデータ（HDOP < 6.0、衛星数 ≥ 5、hAcc ≤ 20m、速度 ≤ 200km/h、直前有効点からの到達可能性チェック）
```
date,time,lat,lng,alt,spd,siv,hdop,hacc,vacc
2024/01/01,12:00:00,35.6895000,139.6917000,50.0,0.0,12,1.2,3.5,5.1
```
旧ファームウェアのファイルは `hacc,vacc` 列が無い8列。GPX変換側は列数の違いを吸収する。

### 生データ（Raw CSV）
フィルタリング前の全GNSSメッセージ
```
date,time,lat,lng,alt,spd,siv,hdop,fixType,pdop,...
```

## デバイスボタン操作

| ボタン | 機能 |
|--------|----------|
| ボタンA | 表示モード切替（詳細/簡易） |
| ボタンB | 記録停止（確認ダイアログあり） |
| ボタンC | 停止確認のキャンセル |

## GPX変換トリガー方法

### 自動トリガー（Cron）
Scheduler Workerは毎時0分に自動的に実行され、Pages Functionsを呼び出します。

```bash
# Schedulerのステータスを確認
curl https://gpx-converter-scheduler.<account>.workers.dev/test
```

### 手動トリガー（HTTP）
変換の起動には共有シークレット `CRON_SECRET`（`cloud/.config/.dev.vars`、デプロイスクリプトが登録）が必須。無い・違う場合は401になる。
```bash
# Scheduler経由でトリガー
curl -X POST -H "Authorization: Bearer $CRON_SECRET" https://gpx-converter-scheduler.<account>.workers.dev/trigger

# Pages Functionsを直接トリガー
curl -X POST -H "Authorization: Bearer $CRON_SECRET" https://gpx-converter.<account>.pages.dev/gpx-converter

# クリーナー変更後に全期間のGPXを再生成（既存GPXを上書き。1回5ファイルずつ、remainingが0になるまで繰り返す）
while curl -s -X POST -H "Authorization: Bearer $CRON_SECRET" "https://gpx-converter.<account>.pages.dev/gpx-converter?force=1&days=0&limit=5" | tee /dev/stderr | grep -qv '"remaining":0'; do :; done
```
