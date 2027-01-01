/*
 * SPDX-FileCopyrightText: 2026 M5Stack Technology CO LTD
 *
 * SPDX-License-Identifier: MIT
 */
#pragma once
#include "../modifiable.h"
#include "../utils/random.h"
#include <smooth_ui_toolkit.hpp>
// #include <mooncake_log.h>
#include <hal/hal.h>
#include <cstdint>

namespace stackchan {

/**
 * @brief
 *
 */
class IdleMotionModifier : public Modifier {
public:
    IdleMotionModifier(uint32_t interval_min = 3000, uint32_t interval_max = 6000)
        : _interval_min(interval_min), _interval_max(interval_max)
    {
        _next_tick = GetHAL().millis() + 1000;  // 启动 1 秒后开始第一次动作
    }

    void pause()
    {
        _paused = true;
    }
    void resume()
    {
        if (_paused) {
            _paused    = false;
            _next_tick = GetHAL().millis() + 500;
        }
    }

    void _update(Modifiable& stackchan) override
    {
        if (_paused || !stackchan.hasAvatar()) return;

        uint32_t now = GetHAL().millis();

        // 如果时间没到，直接跳过
        if (now < _next_tick) {
            return;
        }

        // 如果上次动作还没做完，就把下一次尝试推迟 500ms，避免指令堆积
        if (stackchan.motion().isMoving()) {
            _next_tick = now + 500;
            return;
        }

        // 执行动作
        perform_idle_motion(stackchan);

        // 算下一次的时间间隔
        uint32_t delay = Random::getInstance().getInt(_interval_min, _interval_max);
        _next_tick     = now + delay;
        // mclog::info("next idle motion in {} ms", delay);
    }

private:
    void perform_idle_motion(Modifiable& stackchan)
    {
        auto& motion = stackchan.motion();
        if (motion.isModifyLocked()) {
            return;
        }

        // IMPORTANT: use ABSOLUTE target angles only. The servo position reads on this
        // board fail (return -1), so any move computed relative to getCurrentAngles()
        // thinks the head is at (0, 30) and keeps twitching near the bottom -> looks
        // frozen. Absolute targets (same path dance uses) move reliably.
        // Pitch usable range ~30..870, center ~450; keep idle in a lively 220..680.
        int action = Random::getInstance().getInt(0, 100);

        if (action < 45) {
            // Look around to a wide absolute spot
            int target_yaw   = Random::getInstance().getInt(-650, 650);
            int target_pitch = Random::getInstance().getInt(250, 680);
            int speed        = Random::getInstance().getInt(150, 280);
            motion.moveWithSpeed(target_yaw, target_pitch, speed);
        } else if (action < 70) {
            // Quick glance further out, faster
            int target_yaw   = Random::getInstance().getInt(-800, 800);
            int target_pitch = Random::getInstance().getInt(300, 620);
            int speed        = Random::getInstance().getInt(280, 450);
            motion.moveWithSpeed(target_yaw, target_pitch, speed);
        } else if (action < 88) {
            // Gentle tilt/nod around a mid pose
            int target_yaw   = Random::getInstance().getInt(-250, 250);
            int target_pitch = Random::getInstance().getInt(300, 650);
            int speed        = Random::getInstance().getInt(130, 230);
            motion.moveWithSpeed(target_yaw, target_pitch, speed);
        } else {
            // Recenter (yaw home, comfortable pitch)
            int target_pitch = Random::getInstance().getInt(400, 520);
            int speed        = Random::getInstance().getInt(130, 250);
            motion.moveWithSpeed(0, target_pitch, speed);
        }
    }

    uint32_t _interval_min;
    uint32_t _interval_max;
    uint32_t _next_tick = 0;
    bool _paused        = false;
};

}  // namespace stackchan
