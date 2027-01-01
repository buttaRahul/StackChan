/*
 * SPDX-FileCopyrightText: 2026 M5Stack Technology CO LTD
 *
 * SPDX-License-Identifier: MIT
 */
#pragma once
#include "../modifiable.h"
#include "../animation/animation.h"

namespace stackchan {

class DanceModifier : public Modifier {
public:
    /**
     * @brief Happy dance
     * - Swaying left and right
     * - Eyes squinting (Happy expression)
     * - Mouth open
     */
    // Vigorous bop: big diagonal bounces, wide fast sways, and up/down nods.
    // Pitch center ~450, up ~720, down ~200 (30..870 limit); yaw up to +/-850 (+/-1280 limit).
    inline static const animation::KeyframeSequence Happy = {
        // Center, prepare (eyes happy, mouth open)
        {{0, 0, 0, 100}, {0, 0, 0, 100}, {0, 0, 0, 0}, {0, 400}, {450, 400}, 350},
        // Diagonal: down-left
        {{-10, 0, 0, 50}, {-10, 0, 0, 50}, {0, 0, 0, 50}, {650, 700}, {230, 700}, 320},
        // Diagonal: up-right
        {{10, 0, 0, 50}, {10, 0, 0, 50}, {0, 0, 0, 50}, {-650, 700}, {700, 700}, 320},
        // Diagonal: down-right
        {{10, 0, 0, 50}, {10, 0, 0, 50}, {0, 0, 0, 50}, {-650, 700}, {230, 700}, 320},
        // Diagonal: up-left
        {{-10, 0, 0, 50}, {-10, 0, 0, 50}, {0, 0, 0, 50}, {650, 700}, {700, 700}, 320},
        // Big fast sway left
        {{-10, 0, 0, 50}, {-10, 0, 0, 50}, {0, 0, 0, 50}, {850, 900}, {480, 700}, 280},
        // Big fast sway right
        {{10, 0, 0, 50}, {10, 0, 0, 50}, {0, 0, 0, 50}, {-850, 900}, {480, 700}, 280},
        // Big fast sway left
        {{-10, 0, 0, 50}, {-10, 0, 0, 50}, {0, 0, 0, 50}, {850, 900}, {480, 700}, 280},
        // Big fast sway right
        {{10, 0, 0, 50}, {10, 0, 0, 50}, {0, 0, 0, 50}, {-850, 900}, {480, 700}, 280},
        // Nod down
        {{0, 0, 0, 100}, {0, 0, 0, 100}, {0, 0, 0, 60}, {0, 600}, {200, 800}, 240},
        // Nod up
        {{0, -10, 0, 100}, {0, -10, 0, 100}, {0, 0, 0, 60}, {0, 600}, {720, 800}, 240},
        // Nod down
        {{0, 0, 0, 100}, {0, 0, 0, 100}, {0, 0, 0, 60}, {0, 600}, {200, 800}, 240},
        // Center, back to normal
        {{0, 0, 0, 100}, {0, 0, 0, 100}, {0, 0, 0, 0}, {0, 400}, {450, 400}, 400},
    };

    /**
     * @brief Robot dance
     * - Stiff, jerky movements
     * - Sharp angles
     * - Eyes fixed open
     */
    // Sharp, stiff, full-range snaps. High speed + short holds = robotic staccato.
    inline static const animation::KeyframeSequence Robot = {
        // Center
        {{0, 0, 0, 100}, {0, 0, 0, 100}, {0, 0, 0, 0}, {0, 700}, {450, 700}, 350},
        // Snap hard left
        {{0, 0, 0, 100}, {0, 0, 0, 100}, {0, 0, 0, 0}, {750, 1000}, {450, 900}, 280},
        // Snap down (keeping left)
        {{0, 0, 0, 100}, {0, 0, 0, 100}, {0, 0, 0, 0}, {750, 1000}, {210, 900}, 280},
        // Snap hard right (keeping down)
        {{0, 0, 0, 100}, {0, 0, 0, 100}, {0, 0, 0, 0}, {-750, 1000}, {210, 900}, 400},
        // Snap up (keeping right)
        {{0, 0, 0, 100}, {0, 0, 0, 100}, {0, 0, 0, 0}, {-750, 1000}, {710, 900}, 280},
        // Snap diagonal: up-left
        {{0, 0, 0, 100}, {0, 0, 0, 100}, {0, 0, 0, 0}, {750, 1000}, {710, 900}, 280},
        // Snap center
        {{0, 0, 0, 100}, {0, 0, 0, 100}, {0, 0, 0, 0}, {0, 1000}, {450, 900}, 300},
    };

    /**
     * @brief Panic dance
     * - Fast shaking
     * - Eyes wide open (surprised)
     * - Mouth wide open
     */
    // Fast, big frantic shaking around center (pitch ~350-550, wide yaw).
    inline static const animation::KeyframeSequence Panic = {
        // Start Panic (eyes/mouth wide)
        {{0, 0, 0, 100}, {0, 0, 0, 100}, {0, 0, 0, 100}, {0, 1000}, {450, 1000}, 90},
        // Shake 1
        {{0, 0, 0, 100}, {0, 0, 0, 100}, {0, 0, 0, 100}, {500, 1000}, {550, 1000}, 90},
        // Shake 2
        {{0, 0, 0, 100}, {0, 0, 0, 100}, {0, 0, 0, 100}, {-500, 1000}, {350, 1000}, 90},
        // Shake 3
        {{0, 0, 0, 100}, {0, 0, 0, 100}, {0, 0, 0, 100}, {500, 1000}, {550, 1000}, 90},
        // Shake 4
        {{0, 0, 0, 100}, {0, 0, 0, 100}, {0, 0, 0, 100}, {-500, 1000}, {350, 1000}, 90},
        // Shake 5
        {{0, 0, 0, 100}, {0, 0, 0, 100}, {0, 0, 0, 100}, {500, 1000}, {550, 1000}, 90},
        // Shake 6
        {{0, 0, 0, 100}, {0, 0, 0, 100}, {0, 0, 0, 100}, {-500, 1000}, {350, 1000}, 90},
        // Calm down
        {{0, 0, 0, 100}, {0, 0, 0, 100}, {0, 0, 0, 0}, {0, 300}, {450, 300}, 500},
    };

    /**
     * @brief Look Around
     * - Slow scanning of the environment
     */
    // Wide, smooth environment scan. Pitch now uses the real range (up = high ~730,
    // down = low ~180); the old preset sent pitch negative so "look up" clamped to the floor.
    inline static const animation::KeyframeSequence LookAround = {
        // Center
        {{0, 0, 0, 100}, {0, 0, 0, 100}, {0, 0, 0, 0}, {0, 250}, {450, 250}, 700},
        // Look far left
        {{-20, 0, 0, 100}, {-20, 0, 0, 100}, {0, 0, 0, 20}, {900, 250}, {450, 250}, 1200},
        // Look far right
        {{20, 0, 0, 100}, {20, 0, 0, 100}, {0, 0, 0, 20}, {-900, 250}, {450, 250}, 1200},
        // Look up
        {{0, -20, 0, 100}, {0, -20, 0, 100}, {0, 0, 0, 40}, {0, 250}, {730, 250}, 1100},
        // Look down
        {{0, 20, 0, 100}, {0, 20, 0, 100}, {0, 0, 0, 40}, {0, 250}, {180, 250}, 1100},
        // Center
        {{0, 0, 0, 100}, {0, 0, 0, 100}, {0, 0, 0, 0}, {0, 250}, {450, 250}, 700},
    };

    /**
     * @brief Nod ("yes") - pitch up/down oscillation, yaw centered.
     */
    // Deep, clear up/down nod: pitch swings full range (down ~50, up ~720), yaw held at 0.
    inline static const animation::KeyframeSequence Nod = {
        {{0, 0, 0, 100}, {0, 0, 0, 100}, {0, 0, 0, 0}, {0, 500}, {400, 500}, 120},
        {{0, 0, 0, 100}, {0, 0, 0, 100}, {0, 0, 0, 0}, {0, 800}, {720, 900}, 230},
        {{0, 0, 0, 100}, {0, 0, 0, 100}, {0, 0, 0, 0}, {0, 800}, {50, 900}, 230},
        {{0, 0, 0, 100}, {0, 0, 0, 100}, {0, 0, 0, 0}, {0, 800}, {720, 900}, 230},
        {{0, 0, 0, 100}, {0, 0, 0, 100}, {0, 0, 0, 0}, {0, 800}, {50, 900}, 230},
        {{0, 0, 0, 100}, {0, 0, 0, 100}, {0, 0, 0, 0}, {0, 500}, {400, 500}, 250},
    };

    /**
     * @brief Shake ("no") - yaw left/right oscillation, pitch centered.
     */
    inline static const animation::KeyframeSequence Shake = {
        {{0, 0, 0, 100}, {0, 0, 0, 100}, {0, 0, 0, 0}, {0, 500}, {450, 500}, 150},
        {{0, 0, 0, 100}, {0, 0, 0, 100}, {0, 0, 0, 0}, {550, 900}, {450, 500}, 200},
        {{0, 0, 0, 100}, {0, 0, 0, 100}, {0, 0, 0, 0}, {-550, 900}, {450, 500}, 200},
        {{0, 0, 0, 100}, {0, 0, 0, 100}, {0, 0, 0, 0}, {550, 900}, {450, 500}, 200},
        {{0, 0, 0, 100}, {0, 0, 0, 100}, {0, 0, 0, 0}, {-550, 900}, {450, 500}, 200},
        {{0, 0, 0, 100}, {0, 0, 0, 100}, {0, 0, 0, 0}, {0, 500}, {450, 500}, 250},
    };

    DanceModifier(const animation::KeyframeSequence& sequence) : _timeline(sequence, false)
    {
        _timeline.start();
    }

    void _update(Modifiable& stackchan) override
    {
        _timeline.update();
        if (_timeline.isFinished()) {
            requestDestroy();
        }
    }

private:
    animation::Timeline _timeline;
};

}  // namespace stackchan
