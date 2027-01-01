/*
 * SPDX-FileCopyrightText: 2026 M5Stack Technology CO LTD
 *
 * SPDX-License-Identifier: MIT
 */
#include "app_usb_speaker.h"
#include <hal/hal.h>
#include <mooncake.h>
#include <mooncake_log.h>
#include <apps/common/common.h>
#include <assets/assets.h>
#include <board.h>
#include <audio/audio_codec.h>
#include <lvgl.h>
#include <esp_system.h>
#include <cstring>
#include <vector>
#include "usb_device_uac.h"

using namespace mooncake;

static const std::string_view _tag = "AppUsbSpeaker";

namespace {

// The codec + a reusable PCM buffer, accessed only from the single UAC task.
AudioCodec* s_codec = nullptr;
std::vector<int16_t> s_pcm;

// UAC speaker output: the computer's PCM arrives here; hand it to the speaker.
// Configured as 24 kHz / mono / 16-bit to match the CoreS3 codec (CONFIG_UAC_*),
// so no conversion is needed.
esp_err_t usb_spk_output_cb(uint8_t* buf, size_t len, void* /*ctx*/)
{
    if (s_codec == nullptr) {
        return ESP_OK;
    }
    const size_t samples = len / sizeof(int16_t);
    s_pcm.resize(samples);
    std::memcpy(s_pcm.data(), buf, samples * sizeof(int16_t));
    s_codec->OutputData(s_pcm);
    return ESP_OK;
}

}  // namespace

AppUsbSpeaker::AppUsbSpeaker()
{
    setAppInfo().name           = "SPEAKER";
    static auto icon            = assets::get_image("icon_bell.bin");
    setAppInfo().icon           = (void*)&icon;
    static uint32_t theme_color = 0x5AC8FF;
    setAppInfo().userData       = (void*)&theme_color;
}

void AppUsbSpeaker::onCreate()
{
    mclog::tagInfo(_tag, "on create");
}

void AppUsbSpeaker::onOpen()
{
    mclog::tagInfo(_tag, "on open");

    LvglLockGuard lock;

    // Take the speaker (no voice engine runs in launcher/app mode).
    s_codec = Board::GetInstance().GetAudioCodec();
    if (s_codec) {
        s_codec->EnableOutput(true);
        s_codec->SetOutputVolume(100);  // max; the computer scales volume on its side
    }

    // --- UI ---
    lv_obj_t* scr = lv_screen_active();
    lv_obj_set_style_bg_color(scr, lv_color_hex(0x0E1A24), LV_PART_MAIN);

    lv_obj_t* title = lv_label_create(scr);
    lv_label_set_text(title, "USB SPEAKER");
    lv_obj_set_style_text_color(title, lv_color_hex(0x5AC8FF), 0);
    lv_obj_align(title, LV_ALIGN_CENTER, 0, -34);

    lv_obj_t* hint = lv_label_create(scr);
    lv_label_set_long_mode(hint, LV_LABEL_LONG_WRAP);
    lv_obj_set_width(hint, 260);
    lv_obj_set_style_text_align(hint, LV_TEXT_ALIGN_CENTER, 0);
    lv_obj_set_style_text_color(hint, lv_color_hex(0xB8D4E0), 0);
    lv_label_set_text(hint,
                      "Pick \"Pixie Speaker\" as your computer's output.\n"
                      "Swipe up to exit (restarts).");
    lv_obj_align(hint, LV_ALIGN_CENTER, 0, 14);

    view::create_home_indicator([&]() { close(); }, 0x5AC8FF, 0x11303F);
    view::create_status_bar(0x5AC8FF, 0x11303F);

    // --- Start USB Audio Class (this initializes TinyUSB and takes over the
    //     native USB; the serial/flashing console stops until the next reboot) ---
    uac_device_config_t config = {};
    config.output_cb           = usb_spk_output_cb;
    config.cb_ctx              = nullptr;
    esp_err_t err              = uac_device_init(&config);
    _uac_started               = (err == ESP_OK);
    mclog::tagInfo(_tag, "uac_device_init -> {}", (int)err);

    if (!_uac_started) {
        lv_label_set_text(hint, "Could not start USB audio.\nSwipe up to exit (restarts).");
    }
}

void AppUsbSpeaker::onRunning()
{
    LvglLockGuard lock;
    view::update_home_indicator();
}

void AppUsbSpeaker::onClose()
{
    mclog::tagInfo(_tag, "on close");
    // UAC has claimed the native USB; a clean reboot restores the console/flashing
    // and returns to normal mode.
    if (_uac_started) {
        esp_restart();
    }
}
