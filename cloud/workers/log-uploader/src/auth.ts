/**
 * 共有シークレットによる呼び出し元の認証
 */

async function sha256(text: string): Promise<Uint8Array> {
  return new Uint8Array(await crypto.subtle.digest("SHA-256", new TextEncoder().encode(text)));
}

/**
 * `Authorization: Bearer <secret>` を検証する。
 * シークレットが未設定の場合は常に拒否する（設定漏れで公開状態にしないため）。
 * ハッシュ同士を最後まで比較し、応答時間から値を推測されないようにする。
 */
export async function isAuthorized(request: Request, secret: string | undefined): Promise<boolean> {
  if (!secret) {
    console.error("Upload token is not configured; rejecting request");
    return false;
  }
  const [actual, expected] = await Promise.all([
    sha256(request.headers.get("Authorization") ?? ""),
    sha256(`Bearer ${secret}`),
  ]);
  let diff = 0;
  for (let i = 0; i < expected.length; i++) {
    diff |= actual[i] ^ expected[i];
  }
  return diff === 0;
}
