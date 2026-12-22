// This file is a part of media_kit
// (https://github.com/media-kit/media-kit).
//
// Windows D3D11 frame enhancer entry points. The implementation stays dormant
// unless an enhancer is explicitly registered for a player handle.

#include "include/media_kit_video/media_kit_video_frame_enhancer.h"

#include <cmath>
#include <memory>
#include <utility>

#include "video_output_manager.h"

extern "C" {

int32_t MediaKitVideoSetFrameEnhancer(
    int64_t handle,
    const MediaKitVideoFrameEnhancerDesc* desc) {
  if (desc == nullptr ||
      desc->struct_size < sizeof(MediaKitVideoFrameEnhancerDesc) ||
      desc->api_version != MEDIA_KIT_VIDEO_FRAME_ENHANCER_API_VERSION ||
      desc->process_frame == nullptr) {
    return MEDIA_KIT_VIDEO_ENHANCER_INVALID_ARGUMENT;
  }
  MediaKitVideoFrameEnhancerDesc normalized = *desc;
  double scale = normalized.output_scale;
  if (!std::isfinite(scale) || scale < 1.0) {
    scale = 1.0;
  } else if (scale > 4.0) {
    scale = 4.0;
  }
  normalized.output_scale = scale;
  std::shared_ptr<VideoFrameEnhancer> enhancer(
      new VideoFrameEnhancer(normalized),
      [](VideoFrameEnhancer* value) {
        if (value->desc.release != nullptr &&
            value->desc.user_data != nullptr) {
          value->desc.release(value->desc.user_data);
        }
        delete value;
      });
  VideoOutputManager* manager = GetActiveVideoOutputManager();
  if (manager == nullptr) {
    return MEDIA_KIT_VIDEO_ENHANCER_UNSUPPORTED;
  }
  return manager->SetFrameEnhancer(handle, std::move(enhancer));
}

int32_t MediaKitVideoClearFrameEnhancer(int64_t handle) {
  VideoOutputManager* manager = GetActiveVideoOutputManager();
  if (manager == nullptr) {
    return MEDIA_KIT_VIDEO_ENHANCER_UNSUPPORTED;
  }
  return manager->ClearFrameEnhancer(handle);
}

}  // extern "C"
