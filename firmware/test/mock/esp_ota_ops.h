#pragma once
// host-test stand-in for the ESP-IDF OTA API
typedef int esp_err_t; struct esp_partition_t { int n; };
enum esp_ota_img_states_t { ESP_OTA_IMG_VALID = 2, ESP_OTA_IMG_PENDING_VERIFY = 1 };
#define ESP_OK 0
inline esp_ota_img_states_t g_otaState = ESP_OTA_IMG_VALID; inline int g_otaMarked = 0, g_otaRolledBack = 0;
inline esp_partition_t g_part{0};
inline const esp_partition_t* esp_ota_get_running_partition() { return &g_part; }
inline esp_err_t esp_ota_get_state_partition(const esp_partition_t*, esp_ota_img_states_t* s) { *s = g_otaState; return ESP_OK; }
inline esp_err_t esp_ota_mark_app_valid_cancel_rollback() { g_otaMarked++; g_otaState = ESP_OTA_IMG_VALID; return ESP_OK; }
inline esp_err_t esp_ota_mark_app_invalid_rollback_and_reboot() { g_otaRolledBack++; return ESP_OK; }
