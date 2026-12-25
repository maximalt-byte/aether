/* Aether application entry point. */
#include "esp_log.h"
#include "sdkconfig.h"
#include "nvs_flash.h"
#include "board.h"
#include "coproc.h"
#include "os_ui.h"
#include "os_update.h"
#include "os_core.h"
#include "svc_vendor.h"
#include "vendor_db.h"
#include "os_power.h"
#include "os_kbdled.h"
#include "os_i18n.h"
#include "os_haptic.h"
#include "os_notify.h"
#include "os_front_led.h"
#include "os_magcal.h"
#include "os_time.h"
#include "os_audio.h"
#include "os_input.h"
#include "os_store.h"
#include "os_setup.h"
#include "os_lock.h"
#include "svc_alarms.h"
#include "svc_gnss.h"
#include "os_powermenu.h"
#include "svc_mesh.h"
#include "svc_tiles.h"
#include "os_svc.h"
#include "svc_scan.h"
#include "svc_calendar.h"
#include "svc_timer.h"
#include "svc_net.h"
#include "app_launcher.h"
#include "app_alarms.h"
#include "app_calculator.h"
#include "app_calendar.h"
#include "app_notes.h"
#include "app_contacts.h"
#include "app_meshtastic.h"
#include "app_webchat.h"
#include "app_stopwatch.h"
#include "app_timer.h"
#include "app_compass.h"
#include "app_files.h"
#include "app_camera.h"
#include "app_gallery.h"
#include "app_gpsinfo.h"
#include "app_level.h"
#include "app_maps.h"
#include "app_music.h"
#include "app_recorder.h"
#include "app_traffic.h"
#include "app_ble.h"
#include "app_nfc.h"
#ifdef CONFIG_LILYGO_DEVICE_DRIVER_T_DISPLAY_P4_AIR
#include "app_infrared.h"
#endif
#include "app_subghz.h"
#include "app_espectro.h"
#include "app_wifi.h"
#include "app_net.h"
#include "app_store.h"
#include "app_updates.h"
#include "app_settings.h"
#include "os_appload.h"
#include "os_filesvc.h"
#include "webchat_lifecycle.h"

static const char *TAG = "aether";

static void start_shell(void)
{
    app_launcher_register();
    app_maps_register();
    app_compass_register();
    app_level_register();
    app_gpsinfo_register();
    app_camera_register();
    app_gallery_register();
    app_notes_register();
    app_contacts_register();
    app_meshtastic_register();
    app_webchat_register();
    app_calendar_register();
    app_calculator_register();
    app_stopwatch_register();
    app_timer_register();
    app_alarms_register();
    app_music_register();
    app_recorder_register();
    app_files_register();
    app_traffic_register();
    app_ble_register();
    app_wifi_register();
    app_net_register();
    app_nfc_register();
#ifdef CONFIG_LILYGO_DEVICE_DRIVER_T_DISPLAY_P4_AIR
    app_infrared_register();
#endif
    app_subghz_register();
    app_espectro_register();
    os_appload_init();
    app_store_register();
    app_updates_register();
    app_settings_register();
    os_powermenu_register_app();
    os_core_start();
    os_lock_init();
    os_filesvc_start();
    svc_net_start();
    net_hosted_install();
    svc_tiles_init();
    svc_gnss_start();
    if (os_radio_any(OS_RADIO_RID | OS_RADIO_WIFI | OS_RADIO_BT)) svc_scan_start();
    os_update_boot();
    svc_mesh_start();
    svc_timer_init();
    svc_alarms_init();
    svc_calendar_init();
    if (!os_time_is_set() && !svc_net_available()) svc_gnss_request_time_sync();
    /* HTTP is never exposed before an IP address exists. The LVGL timer
     * starts and stops it on network changes and shows a QR on the UI thread. */
    webchat_lifecycle_start();
}

static void coproc_release(void)
{
    svc_net_wifi_disconnect();
    svc_scan_stop();
    if (!coproc_is_up()) board_coproc_power(false);
}

void app_main(void)
{
    esp_err_t ret = nvs_flash_init();
    if (ret == ESP_ERR_NVS_NO_FREE_PAGES || ret == ESP_ERR_NVS_NEW_VERSION_FOUND) {
        ESP_LOGW(TAG, "NVS needs erasing (%s); settings reset", esp_err_to_name(ret));
        ESP_ERROR_CHECK(nvs_flash_erase());
        ret = nvs_flash_init();
    }
    if (ret != ESP_OK) ESP_LOGE(TAG, "NVS unavailable (%s)", esp_err_to_name(ret));

    extern const uint8_t coproc_image_start[] asm("_binary_coproc_image_bin_start");
    extern const uint8_t coproc_image_end[] asm("_binary_coproc_image_bin_end");
    os_update_init(coproc_image_start, (size_t)(coproc_image_end - coproc_image_start));
    coproc_init();
    os_store_init();
    vendor_db_init();
    svc_vendor_init();
    os_i18n_init();
    os_time_init();
    os_magcal_init();
    os_haptic_init();
    if (board_init() != ESP_OK) { ESP_LOGE(TAG, "board_init failed; halting"); return; }
    os_time_restore_from_rtc();
    os_radio_apply();
    os_svc_set_coproc_release(coproc_release);
    const board_info_t *bi = board_info();
    static const char *const kVariant[] = {"V1", "AIR", "V2"};
    const char *variant = (unsigned)bi->target < 3 ? kVariant[bi->target] : "?";
    ESP_LOGI(TAG, "Aether on %s (%s) %dx%d kbd=%s mic=%s sd=%s bat=%d%%", bi->model, variant,
        bi->screen_w, bi->screen_h, bi->has_keyboard ? "yes" : "no",
        bi->has_mic ? "yes" : "no", bi->sd_mounted ? "mounted" : "no", board_battery_percent());
#if OS_FRONT_LED_SUPPORTED
    os_front_led_init();
#endif
    if (os_ui_init() != ESP_OK) { ESP_LOGE(TAG, "os_ui_init failed; halting"); return; }
    os_power_init();
    os_notify_set_wake(os_power_wake);
    os_power_button_start();
    os_kbdled_init();
    os_audio_init();
    os_input_init();
    os_setup_start(start_shell);
}
