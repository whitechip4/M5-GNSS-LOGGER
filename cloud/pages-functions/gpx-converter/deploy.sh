#!/bin/bash
# Deploy script for Cloudflare Pages Functions
# This script sources .env for sensitive values and temporarily
# substitutes environment variables in wrangler.toml before deployment.

set -e

# Change to script directory
cd "$(dirname "$0")"

# Load environment variables from ../../.config/.dev.vars (common config)
set -a
source ../../.config/.dev.vars
set +a

# Check required variables
if [ -z "$R2_BUCKET_NAME" ]; then
  echo "Error: R2_BUCKET_NAME not set in .dev.vars"
  exit 1
fi

if [ -z "$CLOUDFLARE_ACCOUNT_ID" ]; then
  echo "Error: CLOUDFLARE_ACCOUNT_ID not set in .dev.vars"
  exit 1
fi

# CLOUDFLARE_API_TOKEN が無ければ wrangler login (OAuth) の認証情報を使う
if [ -z "$CLOUDFLARE_API_TOKEN" ]; then
  echo "CLOUDFLARE_API_TOKEN not set, using wrangler OAuth credentials (run 'npx wrangler login' first)"
  unset CLOUDFLARE_API_TOKEN
fi

if [ -z "$CRON_SECRET" ]; then
  echo "Error: CRON_SECRET not set in .dev.vars (generate one with: openssl rand -hex 32)"
  exit 1
fi

# Cleanup function to restore wrangler.toml on exit
cleanup() {
  if [ -f "wrangler.toml.bak" ]; then
    mv wrangler.toml.bak wrangler.toml
    echo "Restored wrangler.toml from backup"
  fi
}

# Trap exit signals to ensure cleanup runs
trap cleanup EXIT INT TERM

# Create backup of wrangler.toml
cp wrangler.toml wrangler.toml.bak

# Substitute environment variables in wrangler.toml
sed -i "s|\${R2_BUCKET_NAME}|${R2_BUCKET_NAME}|g" wrangler.toml

# Export API token for wrangler (only when set; empty value would override OAuth)
if [ -n "$CLOUDFLARE_API_TOKEN" ]; then
  export CLOUDFLARE_API_TOKEN
fi
export CLOUDFLARE_ACCOUNT_ID

# Register the shared secret used to authenticate callers. Deployments to the
# "production" branch run in the Preview environment unless it is configured as
# the project's production branch, so set it for both environments.
for pages_env in production preview; do
  printf '%s' "$CRON_SECRET" | npx wrangler pages secret put CRON_SECRET --project-name=gpx-converter --env="$pages_env"
done

# Deploy (only public/ is served as static files; functions/ is picked up from this directory)
echo "Deploying to Cloudflare Pages Functions (Production)..."
npx wrangler pages deploy public --project-name=gpx-converter --branch=production --commit-dirty=true

echo "Deployment complete!"
echo "Pages Function URL: https://gpx-converter.<your-account>.workers.dev/gpx-converter"
