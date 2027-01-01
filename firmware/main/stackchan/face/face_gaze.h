// Pure, device-free math that turns face-detector boxes into incremental head
// moves. Header-only and dependency-free so it is cheap to include and could be
// unit-tested on the host. Part of the StackChan face-tracking feature.
#pragma once
#include <cmath>

namespace face {

// A detector box in frame pixels, with its confidence.
struct Box {
    int x0 = 0, y0 = 0, x1 = 0, y1 = 0;
    float score = 0.0f;
};

// The face we chose to follow this frame, as an offset from the centre of the
// image in normalised [-1, 1] units (cx: + is to the right, cy: + is down).
struct Face {
    bool  found = false;
    float cx = 0.0f, cy = 0.0f;
    int   area = 0;        // box area in px; larger means closer
    float score = 0.0f;
};

namespace gaze {

constexpr float kMinScore       = 0.5f;   // detector cut-off for a real face
constexpr float kConfidentScore = 0.7f;   // at/above this, act on a single sighting
constexpr int   kMinSidePx      = 14;      // ignore boxes smaller than this (noise)

inline float clampf(float v, float lo, float hi) { return v < lo ? lo : (v > hi ? hi : v); }

// Pick the largest confident box and return it as a centre offset. The aim point
// sits a little above the box centre so the head meets the eyes, not the chin.
inline Face Choose(const Box* boxes, int count, int w, int h) {
    Face f;
    if (boxes == nullptr || w <= 0 || h <= 0) return f;
    for (int i = 0; i < count; ++i) {
        const Box& b = boxes[i];
        const int bw = b.x1 - b.x0, bh = b.y1 - b.y0;
        if (b.score < kMinScore || bw < kMinSidePx || bh < kMinSidePx) continue;
        if (bw >= w * 9 / 10 && bh >= h * 9 / 10) continue;   // fills the frame: not a face
        const int area = bw * bh;
        if (area <= f.area) continue;
        f.found = true;
        f.area  = area;
        f.score = b.score;
        f.cx = ((b.x0 + b.x1) * 0.5f) / w * 2.0f - 1.0f;
        f.cy = (b.y0 + 0.40f * bh) / h * 2.0f - 1.0f;
    }
    f.cx = clampf(f.cx, -1.0f, 1.0f);
    f.cy = clampf(f.cy, -1.0f, 1.0f);
    return f;
}

inline int SightingsNeeded(float score) { return score >= kConfidentScore ? 1 : 2; }

// Turning a face offset into a relative head move.
constexpr float kDeadX = 0.11f, kDeadY = 0.14f;              // ignore small offsets (jitter)
constexpr float kHalfFovXDeg = 30.0f, kHalfFovYDeg = 22.0f;  // approx camera half field of view
constexpr float kGainX = 0.70f, kGainY = 0.65f;              // fraction of the error per step
constexpr float kMaxYawStepDeg = 14.0f, kMaxPitchStepDeg = 9.0f;
constexpr float kMinStepDeg = 2.0f;                          // below this, treat as centred

struct Move { bool go = false; float yaw_deg = 0.0f, pitch_deg = 0.0f; };

// Relative head move (degrees). dir_x / dir_y are +1 or -1 and encode which way
// the head must turn for this camera mounting; the tracker learns them at runtime.
inline Move PlanMove(const Face& f, int dir_x, int dir_y) {
    Move m;
    if (!f.found) return m;
    const float ex = std::fabs(f.cx) < kDeadX ? 0.0f : f.cx;
    const float ey = std::fabs(f.cy) < kDeadY ? 0.0f : f.cy;
    if (ex == 0.0f && ey == 0.0f) return m;
    m.yaw_deg   = clampf(dir_x * ex * kHalfFovXDeg * kGainX, -kMaxYawStepDeg, kMaxYawStepDeg);
    m.pitch_deg = clampf(dir_y * -ey * kHalfFovYDeg * kGainY, -kMaxPitchStepDeg, kMaxPitchStepDeg);
    m.go = std::fabs(m.yaw_deg) >= kMinStepDeg || std::fabs(m.pitch_deg) >= kMinStepDeg;
    return m;
}

// Learns head-move direction per axis. If a move left the face further off centre
// on the same side a few times, the sign was wrong, so flip it.
struct SignGuess {
    int dir = 1;
    int misses = 0;
    // After a real move: the face offset just before and just after it.
    bool Observe(float before, float after) {
        if (std::fabs(before) < 0.20f) return false;        // too centred to judge
        const bool same_side = (before > 0) == (after > 0);
        if (same_side && std::fabs(after) > std::fabs(before) + 0.08f) {
            misses += (std::fabs(after) > std::fabs(before) + 0.18f) ? 2 : 1;
            if (misses >= 3) { dir = -dir; misses = 0; return true; }
        } else if (!same_side || std::fabs(after) < std::fabs(before) - 0.05f) {
            misses = 0;                                     // the move helped; reset
        }
        return false;
    }
    // The face vanished right after a move: a far-off face that disappears was
    // probably pushed out of frame the wrong way.
    bool Vanished(float before) {
        if (std::fabs(before) < 0.35f) return false;
        if (++misses >= 3) { dir = -dir; misses = 0; return true; }
        return false;
    }
};

// Pacing (milliseconds).
constexpr int kLoopMs       = 120;    // between detections
constexpr int kSettleMs     = 180;    // wait after a move for the image to settle
constexpr int kNoFaceHomeMs = 6000;   // drift back to centre after this long with no face

}  // namespace gaze
}  // namespace face
