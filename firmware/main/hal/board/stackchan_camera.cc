#include "stackchan_camera.h"
#include "assets/assets.h"
#include "hal_bridge.h"

bool StackChanCamera::Capture()
{
    hal_bridge::app_play_sound(OGG_CAMERA_SHUTTER);
    return EspVideo::Capture();
}

bool StackChanCamera::StreamCaptures()
{
    return CaptureFrame(false, 0);
}

int StackChanCamera::DetectPixKind() const
{
    switch (frame_.format) {
        case V4L2_PIX_FMT_RGB565:  return 0;  // RGB565 little-endian
        case V4L2_PIX_FMT_RGB565X: return 1;  // RGB565 big-endian (byte-swapped)
        case V4L2_PIX_FMT_YUYV:    return 2;
        case V4L2_PIX_FMT_UYVY:    return 3;
        default:                   return -1;
    }
}
