// esp-dl pretrained face detector (MSR+MNP int8) wrapped for StackChan face
// tracking. Loads the model into PSRAM on first use and returns the face to
// follow. See face_tracker.cc for the control loop.
#pragma once
#include <cstdint>
#include "stackchan/face/face_gaze.h"

namespace face {

// Raw pixel layout of a camera frame, mapped onto esp-dl's input pixel types.
enum class Pix { kUnsupported = -1, kRGB565LE = 0, kRGB565BE = 1, kYUYV = 2, kUYVY = 3 };

namespace detector {
bool Load();       // load the model into PSRAM; true when ready
bool Loaded();
bool Failed();     // model could not be loaded; tracking stays idle
void Release();    // free the model (PSRAM)
int  LastMs();     // last inference time, ms
int  LastCount();  // raw boxes from the last run (before filtering)

// Run detection on a raw frame and pick the face to follow. False if none/error.
bool Detect(const uint8_t* data, int w, int h, Pix pix, Face* out);
}  // namespace detector
}  // namespace face
