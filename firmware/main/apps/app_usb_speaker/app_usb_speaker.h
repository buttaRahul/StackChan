/*
 * SPDX-FileCopyrightText: 2026 M5Stack Technology CO LTD
 *
 * SPDX-License-Identifier: MIT
 */
#pragma once
#include <mooncake.h>

/**
 * @brief USB speaker mode: Pixie enumerates as a USB Audio Class speaker so the
 *        connected computer can play its audio through Pixie's speaker.
 *
 * Starting UAC takes over the native USB (the serial/flashing console stops),
 * so exiting this app reboots the device to restore normal USB behaviour.
 */
class AppUsbSpeaker : public mooncake::AppAbility {
public:
    AppUsbSpeaker();

    void onCreate() override;
    void onOpen() override;
    void onRunning() override;
    void onClose() override;

private:
    bool _uac_started = false;
};
