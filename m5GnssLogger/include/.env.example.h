// M5Stack GNSS Logger Configuration
// Copy this file to .env.h and fill in your actual values
// DO NOT commit this file to version control

#ifndef ENV_H
#define ENV_H

// WiFi Configuration
#define WIFI_SSID "your_wifi_ssid"
#define WIFI_PASSWORD "your_wifi_password"

// Upload Configuration (cloud/workers/log-uploader)
// The token can only add new files. Never put R2 keys on the device.
#define UPLOAD_HOST "gnss-log-uploader.<your-account>.workers.dev"
#define UPLOAD_TOKEN "your_upload_token_here"

#endif  // ENV_H
