#include "stackchan/face/face_tracker.h"

#include <sdkconfig.h>

#if CONFIG_STACKCHAN_FACE_TRACK

#include <atomic>
#include <cmath>

#include <esp_heap_caps.h>
#include <esp_log.h>
#include <esp_timer.h>
#include <freertos/FreeRTOS.h>
#include <freertos/task.h>

#include "stackchan/face/face_detector.h"
#include "stackchan/face/face_gaze.h"
#include "hal/board/hal_bridge.h"
#include <stackchan/stackchan.h>

namespace face {
namespace {
constexpr const char* kTag = "face_trk";

std::atomic<bool> s_active{false};    // robot idle (set each tick by the stackchan task)
std::atomic<bool> s_enabled{true};    // user switch (default on; voice/settings in 1c)
std::atomic<bool> s_started{false};

// Skip a detection while internal SRAM is this low so we never squeeze Wi-Fi /
// TLS / the wake-word engine out of memory.
// esp-dl runs its tensors from PSRAM, so inference barely touches internal SRAM
// (measured: free stayed ~24 KB through a detect). This guard is only a safety
// floor so we never attempt a detect when the system is critically starved.
constexpr size_t kMinInternalFree = 12 * 1024;
constexpr int kWarmupMs = 4000;       // let boot / Wi-Fi / wake-word settle first
constexpr int kMoveSpeed = 450;       // servo speed 0..1000 for a tracking nudge
// esp-dl inference is PSRAM-bandwidth heavy. Rest after each detect so the audio
// task on the other core keeps its PSRAM access (otherwise the task watchdog trips).
// ~300 ms rest + ~150 ms inference gives roughly 2 detections/sec, smooth for following.
constexpr int kDetectRestMs = 300;

// We drive a cached head target (tenths of a degree) ourselves rather than
// trusting live servo position reads, which can return -1 on this hardware.
float s_yaw10 = 0.0f;
float s_pitch10 = 300.0f;

// Servo-safe window (tenths of a degree). Pitch floor/ceiling match the tuned
// range from the servo bring-up; yaw is kept well inside the physical limit.
constexpr float kYawLo = -550.0f, kYawHi = 550.0f;
constexpr float kPitchLo = 40.0f, kPitchHi = 600.0f;
constexpr float kYawHome = 0.0f, kPitchHome = 300.0f;

void SeedTarget() {
    auto& m = GetStackChan().motion();
    const int y = m.getCurrentYawAngle();
    const int p = m.getCurrentPitchAngle();
    s_yaw10   = (y > -900 && y < 900) ? static_cast<float>(y) : kYawHome;
    s_pitch10 = (p >= 0 && p <= 900) ? static_cast<float>(p) : kPitchHome;
}

void TrackerTask(void*) {
    ESP_LOGI(kTag, "face tracker task on core %d", xPortGetCoreID());
    gaze::SignGuess dx, dy;
    int streak = 0;
    bool moved = false, away = false, holding = false, warmed = false;
    float before_x = 0.0f, before_y = 0.0f;
    int64_t settle_until = 0, last_seen = 0, first_active = 0, last_log = 0;

    auto release_lock = [&]() {
        if (holding) { GetStackChan().motion().setModifyLock(false); holding = false; }
    };

    while (true) {
        vTaskDelay(pdMS_TO_TICKS(gaze::kLoopMs));
        const int64_t now = esp_timer_get_time() / 1000;

        if (!s_enabled.load() || !s_active.load() || detector::Failed()) {
            release_lock();
            streak = 0; moved = away = warmed = false;
            last_seen = first_active = 0;
            vTaskDelay(pdMS_TO_TICKS(300));
            continue;
        }

        // Just became active: seed the target from the current head pose and let
        // the system settle before the first (memory-hungry) inference.
        if (first_active == 0) { first_active = now; SeedTarget(); }
        if (!warmed) {
            if (now - first_active < kWarmupMs) continue;
            warmed = true;
        }
        if (now < settle_until) continue;

        const size_t freeram = heap_caps_get_free_size(MALLOC_CAP_INTERNAL);
        const size_t biggest = heap_caps_get_largest_free_block(MALLOC_CAP_INTERNAL);
        if (freeram < kMinInternalFree) {
            if (now - last_log > 4000) {
                ESP_LOGW(kTag, "paused, internal RAM low (free %u, largest block %u, need %u); psram free %u",
                         (unsigned)freeram, (unsigned)biggest, (unsigned)kMinInternalFree,
                         (unsigned)heap_caps_get_free_size(MALLOC_CAP_SPIRAM));
                last_log = now;
            }
            continue;
        }
        {
            static bool announced = false;
            if (!announced) {
                ESP_LOGI(kTag, "RAM ok (free %u, largest %u); first detect attempt now",
                         (unsigned)freeram, (unsigned)biggest);
                announced = true;
            }
        }

        StackChanCamera* cam = hal_bridge::board_get_camera();
        if (cam == nullptr) continue;
        if (!cam->CaptureForDetect()) continue;
        const uint8_t* data = cam->GetFrameData();
        const int w = cam->GetFrameWidth();
        const int h = cam->GetFrameHeight();
        const int kind = cam->DetectPixKind();
        if (data == nullptr) continue;
        if (kind < 0) {
            static bool warned = false;
            if (!warned) {
                ESP_LOGW(kTag, "unsupported camera pixel format 0x%08x; face tracking idle",
                         (unsigned)cam->GetFrameFormat());
                warned = true;
            }
            continue;
        }

        Face f;
        detector::Detect(data, w, h, static_cast<Pix>(kind), &f);
        vTaskDelay(pdMS_TO_TICKS(kDetectRestMs));  // let the other core reach PSRAM

        if (now - last_log > 10000) {
            ESP_LOGI(kTag, "detect %d ms, face %s, boxes %d, internal free %u",
                     detector::LastMs(), f.found ? "yes" : "no", detector::LastCount(),
                     (unsigned)freeram);
            last_log = now;
        }

        // Take the motion lock while following so idle wandering does not fight us.
        if (!holding) { GetStackChan().motion().setModifyLock(true); holding = true; }

        if (!f.found) {
            streak = 0;
            if (moved) {
                moved = false;
                if (dx.Vanished(before_x)) ESP_LOGW(kTag, "yaw dir -> %d (face lost after move)", dx.dir);
                if (dy.Vanished(before_y)) ESP_LOGW(kTag, "pitch dir -> %d (face lost after move)", dy.dir);
            }
            if (away && last_seen > 0 && now - last_seen >= gaze::kNoFaceHomeMs) {
                GetStackChan().motion().moveWithSpeed((int)kYawHome, (int)kPitchHome, kMoveSpeed);
                s_yaw10 = kYawHome; s_pitch10 = kPitchHome;
                away = false; last_seen = 0;
                ESP_LOGI(kTag, "no face for a while, back to centre");
            }
            continue;
        }

        last_seen = now;
        if (moved) {
            moved = false;
            if (dx.Observe(before_x, f.cx)) ESP_LOGW(kTag, "yaw dir flipped -> %d", dx.dir);
            if (dy.Observe(before_y, f.cy)) ESP_LOGW(kTag, "pitch dir flipped -> %d", dy.dir);
        }
        if (++streak < gaze::SightingsNeeded(f.score)) continue;

        const gaze::Move mv = gaze::PlanMove(f, dx.dir, dy.dir);
        if (!mv.go) { streak = gaze::SightingsNeeded(f.score); continue; }

        const float ty = gaze::clampf(s_yaw10 + mv.yaw_deg * 10.0f, kYawLo, kYawHi);
        const float tp = gaze::clampf(s_pitch10 + mv.pitch_deg * 10.0f, kPitchLo, kPitchHi);
        if (std::fabs(ty - s_yaw10) < 15.0f && std::fabs(tp - s_pitch10) < 15.0f) continue;  // at a limit

        GetStackChan().motion().moveWithSpeed((int)ty, (int)tp, kMoveSpeed);
        ESP_LOGI(kTag, "MOVE yaw %d->%d pitch %d->%d (face cx=%.2f cy=%.2f s=%.2f)",
                 (int)s_yaw10, (int)ty, (int)s_pitch10, (int)tp, f.cx, f.cy, f.score);

        const bool big = std::fabs(ty - s_yaw10) >= 30.0f || std::fabs(tp - s_pitch10) >= 30.0f;
        before_x = big ? f.cx : 0.0f;
        before_y = big ? f.cy : 0.0f;
        moved = big;
        s_yaw10 = ty; s_pitch10 = tp;
        away = true;
        settle_until = (esp_timer_get_time() / 1000) + gaze::kSettleMs;
    }
}
}  // namespace

void Start() {
    if (s_started.exchange(true)) return;
    xTaskCreatePinnedToCore(TrackerTask, "face_trk", 5120, nullptr, 2, nullptr, 1);
}
void SetActive(bool on) { s_active.store(on); }
void SetEnabled(bool on) { s_enabled.store(on); }
bool IsEnabled() { return s_enabled.load(); }
bool IsRunning() { return s_started.load() && !detector::Failed(); }

}  // namespace face

#else  // CONFIG_STACKCHAN_FACE_TRACK

namespace face {
void Start() {}
void SetActive(bool) {}
void SetEnabled(bool) {}
bool IsEnabled() { return false; }
bool IsRunning() { return false; }
}  // namespace face

#endif  // CONFIG_STACKCHAN_FACE_TRACK
