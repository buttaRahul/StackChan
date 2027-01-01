/*
 * SPDX-FileCopyrightText: 2026 M5Stack Technology CO LTD
 *
 * SPDX-License-Identifier: MIT
 */
#include "default.h"
#include <algorithm>

using namespace uitk;
using namespace uitk::lvgl_cpp;
using namespace stackchan::avatar;

// Ported from the HTML avatar lab (320x240 canvas), shifted up so the mouth
// (centre y ~146) and the bottom speech-text area stay clear of the eyes.
static const Vector2i _eye_pos        = Vector2i(-48, -40);
static const Vector2i _eye_min_offset = Vector2i(-16, -14);  // look-around range
static const Vector2i _eye_max_offset = Vector2i(16, 14);
static const int _container_size      = 120;  // square canvas big enough for the largest eye + tilt

DefaultEyes::DefaultEyes(lv_obj_t* parent, lv_color_t primaryColor, lv_color_t secondaryColor, bool isLeftEye)
{
    _is_left_eye     = isLeftEye;
    _primary_color   = primaryColor;
    _secondary_color = secondaryColor;

    _container = std::make_unique<Container>(parent);
    _container->setRadius(0);
    _container->setAlign(LV_ALIGN_CENTER);
    _container->setBorderWidth(0);
    _container->setBgOpa(0);
    _container->removeFlag(LV_OBJ_FLAG_SCROLLABLE);
    _container->setPadding(0, 0, 0, 0);
    _container->setSize(_container_size, _container_size);
    _container->setTransformPivot(_container_size / 2, _container_size / 2);

    // The solid neon "eye"
    _eye = std::make_unique<Container>(_container->get());
    _eye->align(LV_ALIGN_CENTER, 0, 0);
    _eye->setBorderWidth(0);
    _eye->setBgColor(primaryColor);
    _eye->removeFlag(LV_OBJ_FLAG_SCROLLABLE);

    // Shine highlight (above the eye, below the eyelid)
    _highlight = std::make_unique<Container>(_container->get());
    _highlight->setBorderWidth(0);
    _highlight->setBgColor(lv_color_white());
    _highlight->removeFlag(LV_OBJ_FLAG_SCROLLABLE);
    lv_obj_set_style_bg_opa(_highlight->get(), LV_OPA_70, 0);

    // Eyelid: screen-coloured block that slides down to blink
    _eyelid = std::make_unique<Container>(_container->get());
    _eyelid->align(LV_ALIGN_CENTER, 0, 0);
    _eyelid->setBorderWidth(0);
    _eyelid->setBgColor(secondaryColor);
    _eyelid->removeFlag(LV_OBJ_FLAG_SCROLLABLE);

    applyColor(_primary_color);
    Feature::setWeight(100);  // start fully open (eyelid raised), else eye is hidden
    layout();
}

DefaultEyes::~DefaultEyes()
{
    _eyelid.reset();
    _highlight.reset();
    _eye.reset();
    _container.reset();
}

void DefaultEyes::applyColor(lv_color_t color)
{
    if (!_eye) {
        return;
    }
    _eye->setBgColor(color);  // flat neon, no glow
}

// Recompute the eye geometry from base params + breath + blink + look offset.
void DefaultEyes::layout()
{
    if (!_eye) {
        return;
    }

    int W = std::max(6, (int)(_base_w * _breath));
    int H = std::max(4, (int)(_base_h * _breath));
    int R = std::min(_base_radius, std::min(W, H) / 2);

    _eye->setSize(W, H);
    _eye->setRadius(R);
    _eye->align(LV_ALIGN_CENTER, 0, 0);

    _eyelid->setSize(W + 4, H + 4);
    _eyelid->setRadius(R);

    // Shine: small rounded dot near the top-left of the eye
    int hw = std::max(4, W * 24 / 100);
    int hh = std::min(H * 22 / 100, hw);
    if (hh < 3) {
        hh = 3;
    }
    _highlight->setSize(hw, hh);
    _highlight->setRadius(hh / 2);
    _highlight->align(LV_ALIGN_CENTER, -(W * 22 / 100), -(H * 28 / 100));

    // Blink: eyelid slides down from the top as weight drops from 100.
    _eyelid_offset_y = -map_range(_weight, 0, 100, 0, H + 4);
    _eyelid->align(LV_ALIGN_CENTER, 0, 0);
    _eyelid->setY(_eyelid_offset_y);

    // Position the whole eye (base vertical nudge + look-around offset)
    int base_x = _is_left_eye ? _eye_pos.x : -_eye_pos.x;
    int look_x = map_range(_position.x, -100, 100, _eye_min_offset.x, _eye_max_offset.x);
    int look_y = map_range(_position.y, -100, 100, _eye_min_offset.y, _eye_max_offset.y);
    _container->setPos(base_x + look_x, _eye_pos.y + (int)(_base_dy * _breath) + look_y);

    _container->setRotation(_base_tilt + _extra_rot);
}

void DefaultEyes::setPosition(const Vector2i& position)
{
    Element::setPosition(position);
    layout();
}

void DefaultEyes::setWeight(int weight)
{
    Feature::setWeight(weight);
    layout();
}

void DefaultEyes::setRotation(int rotation)
{
    Element::setRotation(rotation);
    _extra_rot = rotation;
    layout();
}

void DefaultEyes::setSize(int size)
{
    Feature::setSize(size);
    // Treat size as a gentle breathing scale (0 -> 1.0), never a shape change.
    if (size < -100) size = -100;
    if (size > 100) size = 100;
    _breath = map_range(size, -100, 100, 92, 108) / 100.0f;
    layout();
}

void DefaultEyes::setEmotion(const Emotion& emotion)
{
    if (getIgnoreEmotion()) {
        return;
    }

    // Set base geometry for THIS eye. tilt is given as the left-eye value and
    // mirrored for the right eye; asymmetric emotions set each eye explicitly.
    auto set = [this](int w, int h, int r, int tilt_left, int dy, uint32_t color) {
        _base_w      = w;
        _base_h      = h;
        _base_radius = r;
        _base_dy     = dy;
        _base_tilt   = _is_left_eye ? tilt_left : -tilt_left;
        // Openness is encoded in the eye HEIGHT now, so weight is purely the
        // blink channel: assert fully-open here so the blink modifier's
        // resyncEyeWeights() captures 100 (not a mid-blink value) as "open".
        Feature::setWeight(100);
        applyColor(lv_color_hex(color));
    };

    switch (emotion) {
        case Emotion::Neutral:
            set(58, 78, 27, 0, 0, 0x19E6FF);
            break;
        case Emotion::Happy:
            set(70, 42, 20, 0, 10, 0x49FFA0);  // wide, low, green
            break;
        case Emotion::Angry:
            set(62, 54, 26, 150, 4, 0xFF3B4E);  // slanted inward, red
            break;
        case Emotion::Sad:
            set(54, 52, 24, -150, 8, 0x3E9BFF);  // slanted outward (droopy), blue
            break;
        case Emotion::Doubt:  // "thinking": left eye up/round, right eye squinted
            if (_is_left_eye) {
                set(56, 64, 26, 0, -6, 0xFFC23D);
            } else {
                set(58, 40, 14, 0, 4, 0xFFC23D);
            }
            break;
        case Emotion::Sleepy:
            set(64, 18, 9, 0, 12, 0x9A8CF0);  // thin bar, low, purple
            break;
        case Emotion::Surprised:
            set(80, 86, 40, 0, 0, 0xFFFFFF);  // big round, white
            break;
        case Emotion::Cool:
            set(64, 30, 15, 0, -4, 0x5AC8FF);  // chill half-lids, ice blue
            break;
        case Emotion::Love:
            set(66, 74, 33, 0, 0, 0xFF5FD2);  // big, pink
            break;
        case Emotion::Wink:  // left open, right closed to a line
            if (_is_left_eye) {
                set(58, 78, 27, 0, 0, 0x19E6FF);
            } else {
                set(60, 12, 6, 0, 6, 0x19E6FF);
            }
            break;
        default:
            set(58, 78, 27, 0, 0, 0x19E6FF);
            break;
    }

    layout();
}

void DefaultEyes::setVisible(bool visible)
{
    Element::setVisible(visible);
    _container->setHidden(!visible);
}
