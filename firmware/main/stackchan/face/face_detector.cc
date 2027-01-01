#include "stackchan/face/face_detector.h"

#include <new>

#include <esp_heap_caps.h>
#include <esp_log.h>
#include <esp_timer.h>
#include <sdkconfig.h>

#include "human_face_detect.hpp"

namespace face {
namespace detector {
namespace {
constexpr const char* kTag = "face_det";
constexpr int kMaxBoxes = 8;

HumanFaceDetect* s_model = nullptr;
bool s_failed = false;
int  s_last_ms = 0;
int  s_last_count = 0;

dl::image::pix_type_t ToDlPix(Pix p) {
    switch (p) {
        case Pix::kRGB565LE: return dl::image::DL_IMAGE_PIX_TYPE_RGB565LE;
        case Pix::kRGB565BE: return dl::image::DL_IMAGE_PIX_TYPE_RGB565BE;
        case Pix::kYUYV:     return dl::image::DL_IMAGE_PIX_TYPE_YUYV;
        case Pix::kUYVY:     return dl::image::DL_IMAGE_PIX_TYPE_UYVY;
        default:             return dl::image::DL_IMAGE_PIX_TYPE_RGB565LE;
    }
}
}  // namespace

bool Loaded() { return s_model != nullptr; }
bool Failed() { return s_failed; }
int  LastMs() { return s_last_ms; }
int  LastCount() { return s_last_count; }

bool Load() {
    if (s_model != nullptr) return true;
    if (s_failed) return false;
    // The model graph is many small C++ objects. Nudge the allocator to place
    // plain allocations in PSRAM during the load so it does not consume scarce
    // internal SRAM (nothing here is DMA/ISR data). Restored immediately after.
    const int keep = CONFIG_SPIRAM_MALLOC_ALWAYSINTERNAL;
    const int64_t t0 = esp_timer_get_time();
    heap_caps_malloc_extmem_enable(0);
    s_model = new (std::nothrow) HumanFaceDetect(HumanFaceDetect::MSRMNP_S8_V1);
    heap_caps_malloc_extmem_enable(keep);
    if (s_model == nullptr) {
        s_failed = true;
        ESP_LOGE(kTag, "face model failed to load; face tracking disabled");
        return false;
    }
    ESP_LOGI(kTag, "face model loaded in %d ms (MSR+MNP s8)",
             (int)((esp_timer_get_time() - t0) / 1000));
    return true;
}

void Release() {
    if (s_model == nullptr) return;
    delete s_model;
    s_model = nullptr;
}

bool Detect(const uint8_t* data, int w, int h, Pix pix, Face* out) {
    if (out) *out = Face{};
    if (s_failed || data == nullptr || pix == Pix::kUnsupported || w <= 0 || h <= 0) return false;
    if (s_model == nullptr && !Load()) return false;

    dl::image::img_t img = {};
    img.data = const_cast<uint8_t*>(data);
    img.width = static_cast<uint16_t>(w);
    img.height = static_cast<uint16_t>(h);
    img.pix_type = ToDlPix(pix);

    const int64_t t0 = esp_timer_get_time();
    auto& results = s_model->run(img);
    s_last_ms = static_cast<int>((esp_timer_get_time() - t0) / 1000);
    s_last_count = static_cast<int>(results.size());

    Box boxes[kMaxBoxes];
    int n = 0;
    for (const auto& r : results) {
        if (n >= kMaxBoxes) break;
        if (r.box.size() < 4) continue;
        boxes[n] = Box{r.box[0], r.box[1], r.box[2], r.box[3], r.score};
        ++n;
    }
    Face f = gaze::Choose(boxes, n, w, h);
    if (out) *out = f;
    return f.found;
}

}  // namespace detector
}  // namespace face
