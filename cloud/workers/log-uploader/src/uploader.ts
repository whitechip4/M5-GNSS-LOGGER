import { isAuthorized } from "./auth";

export interface Env {
  BUCKET: R2Bucket;
  /** ロガー本体と共有する、追加専用のトークン（wrangler secret で設定） */
  UPLOAD_TOKEN: string;
}

/** 1ファイルの上限。1日分の記録（約86400行）でも十分に収まる大きさ */
const MAX_UPLOAD_BYTES = 32 * 1024 * 1024;

const PATH_PATTERN = /^\/upload\/(gnss_csv_data_(\d{8})_\d{6}\.csv)$/;
const TIMEZONE_PATTERN = /^[+-]?\d{1,2}$/;
const FIRMWARE_PATTERN = /^[\w.+-]{1,64}$/;

function text(message: string, status: number): Response {
  return new Response(message, { status });
}

/**
 * 記録ファイルを新規に保存する。
 *
 * 本体が盗まれてトークンが漏れても過去の記録に触れられないよう、
 * 読み出し・一覧・削除は用意せず、既存のファイルも上書きしない。
 */
async function handleUpload(request: Request, env: Env): Promise<Response> {
  const match = PATH_PATTERN.exec(new URL(request.url).pathname);
  if (!match) {
    return text("Invalid file name", 400);
  }
  const [, fileName, date] = match;

  const size = Number(request.headers.get("Content-Length") ?? "0");
  if (!request.body || !Number.isSafeInteger(size) || size <= 0) {
    return text("Content-Length is required", 411);
  }
  if (size > MAX_UPLOAD_BYTES) {
    return text("File is too large", 413);
  }

  const customMetadata: Record<string, string> = {};
  const timezone = request.headers.get("X-Timezone") ?? "";
  if (TIMEZONE_PATTERN.test(timezone)) {
    customMetadata.timezone = timezone;
  }
  const firmware = request.headers.get("X-Firmware") ?? "";
  if (FIRMWARE_PATTERN.test(firmware)) {
    customMetadata.firmware = firmware;
  }

  const key = `gnss-data/${date}/${fileName}`;
  const stored = await env.BUCKET.put(key, request.body, {
    onlyIf: new Headers({ "If-None-Match": "*" }),
    httpMetadata: { contentType: "text/csv" },
    customMetadata,
  });
  if (stored) {
    return text("Stored", 200);
  }

  // 保存後に応答だけが届かず再送された場合は、成功として扱う
  const existing = await env.BUCKET.head(key);
  return existing?.size === size ? text("Already stored", 200) : text("Already exists", 409);
}

export default {
  /**
   * PUT /upload/gnss_csv_data_YYYYMMDD_HHMMSS.csv (Authorization: Bearer <UPLOAD_TOKEN>)
   */
  async fetch(request: Request, env: Env): Promise<Response> {
    if (!(await isAuthorized(request, env.UPLOAD_TOKEN))) {
      return text("Unauthorized", 401);
    }
    if (request.method !== "PUT") {
      return text("Method not allowed", 405);
    }
    try {
      return await handleUpload(request, env);
    } catch (error) {
      console.error("Upload failed:", error);
      return text("Upload failed", 500);
    }
  },
};
