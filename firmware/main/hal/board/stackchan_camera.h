#pragma once
#include "esp_video.h"

// EspVideo owns capture, format handling, preview, JPEG and HTTP upload.
// StackChan adds only its shutter sound and the existing LAN video interface.
class StackChanCamera : public EspVideo {
public:
    using EspVideo::EspVideo;

    bool Capture() override;
    bool StreamCaptures();

    auto TryLockFrame()
    {
        return std::unique_lock<std::recursive_mutex>(capture_mutex_, std::try_to_lock);
    }
    const uint8_t* GetFrameData() const
    {
        return frame_.data;
    }
    size_t GetFrameSize() const
    {
        return frame_.len;
    }
    int GetFrameWidth() const
    {
        return frame_.width;
    }
    int GetFrameHeight() const
    {
        return frame_.height;
    }
    int GetFrameFormat() const
    {
        return frame_.format;
    }

    // Grab one fresh raw frame for the face detector, with no shutter sound and
    // no preview push. Returns false if the camera is not streaming.
    bool CaptureForDetect()
    {
        return CaptureFrame(false, 0);
    }

    // Classify the current frame's pixel layout for the face detector:
    // 0 = RGB565LE, 1 = RGB565BE, 2 = YUYV, 3 = UYVY, -1 = unsupported.
    // Defined in stackchan_camera.cc (needs the V4L2 pixel-format constants).
    int DetectPixKind() const;
};
