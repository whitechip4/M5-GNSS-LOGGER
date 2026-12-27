#!/bin/bash
# Deploy the append-only log upload Worker.
# Reads ../../.config/.dev.vars and temporarily substitutes the bucket name in wrangler.toml.

set -euo pipefail
cd "$(dirname "$0")"

set -a
source ../../.config/.dev.vars
set +a

for name in R2_BUCKET_NAME CLOUDFLARE_ACCOUNT_ID CLOUDFLARE_API_TOKEN UPLOAD_TOKEN; do
  if [ -z "${!name:-}" ]; then
    echo "Error: $name not set in ../../.config/.dev.vars"
    exit 1
  fi
done

cleanup() {
  if [ -f wrangler.toml.bak ]; then
    mv wrangler.toml.bak wrangler.toml
  fi
}
trap cleanup EXIT INT TERM
cp wrangler.toml wrangler.toml.bak
sed -i "s|\${R2_BUCKET_NAME}|${R2_BUCKET_NAME}|g" wrangler.toml

npm ci
npx wrangler deploy
printf '%s' "$UPLOAD_TOKEN" | npx wrangler secret put UPLOAD_TOKEN

echo "Set the host name shown above as UPLOAD_HOST in m5GnssLogger/include/.env.h"
