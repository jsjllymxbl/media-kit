// This file is a part of media_kit
// (https://github.com/media-kit/media-kit).
//
// Public C ABI for optional Windows D3D11 frame enhancement plugins.
// Experimental: registered enhancers run on the VideoOutput rendering worker.

#ifndef FLUTTER_PLUGIN_MEDIA_KIT_VIDEO_FRAME_ENHANCER_H_
#define FLUTTER_PLUGIN_MEDIA_KIT_VIDEO_FRAME_ENHANCER_H_

#include <stdint.h>

#if defined(_WIN32)
#include <Windows.h>
#endif

#if defined(_WIN32)
#ifdef FLUTTER_PLUGIN_IMPL
#define MEDIA_KIT_VIDEO_FRAME_ENHANCER_EXPORT __declspec(dllexport)
#else
#define MEDIA_KIT_VIDEO_FRAME_ENHANCER_EXPORT __declspec(dllimport)
#endif
#else
#define MEDIA_KIT_VIDEO_FRAME_ENHANCER_EXPORT
#endif

#ifdef __cplusplus
extern "C" {
#endif

#define MEDIA_KIT_VIDEO_FRAME_ENHANCER_API_VERSION 1u

// Result codes returned by the exported enhancement entry points.
enum MediaKitVideoEnhancerResult {
  MEDIA_KIT_VIDEO_ENHANCER_OK = 0,
  MEDIA_KIT_VIDEO_ENHANCER_INVALID_ARGUMENT = 1,
  MEDIA_KIT_VIDEO_ENHANCER_NOT_FOUND = 2,
  MEDIA_KIT_VIDEO_ENHANCER_UNSUPPORTED = 3,
};

// Information passed to the processor for one decoded/rendered video frame.
//
// All COM pointers are borrowed and only valid for the duration of the
// process_frame callback. The source texture was rendered by libmpv into the
// supplied D3D11 device; implementations must not overwrite the source texture
// if they want to preserve fallback. Write the processed frame into
// target_texture and return 1 to publish it. Returning 0 bypasses the enhancer
// and keeps the original source frame. Negative values are treated as errors.
typedef struct MediaKitVideoFrameInfo {
  uint32_t struct_size;
  uint32_t api_version;
  void* d3d11_device;    // ID3D11Device*
  void* d3d11_context;   // ID3D11DeviceContext*
  void* source_texture;  // ID3D11Texture2D* (BGRA8 UNORM, shared)
  void* target_texture;  // ID3D11Texture2D* (BGRA8 UNORM, shared)
  uint32_t source_width;
  uint32_t source_height;
  uint32_t target_width;
  uint32_t target_height;
  int64_t frame_id;
} MediaKitVideoFrameInfo;

typedef int32_t (*MediaKitVideoProcessFrameFn)(
    void* user_data,
    const MediaKitVideoFrameInfo* frame);

typedef void (*MediaKitVideoReleaseFn)(void* user_data);

typedef struct MediaKitVideoFrameEnhancerDesc {
  uint32_t struct_size;
  uint32_t api_version;
  void* user_data;
  MediaKitVideoProcessFrameFn process_frame;
  // Called exactly once when the enhancer is replaced, cleared or the output
  // is destroyed. May be NULL.
  MediaKitVideoReleaseFn release;
  // Output resolution multiplier. Values <= 1.0 or non-finite are normalized
  // to 1.0; values above 4.0 are clamped to 4.0. Output dimensions are rounded
  // up to even numbers by the host.
  double output_scale;
} MediaKitVideoFrameEnhancerDesc;

// Attach or replace the frame enhancer for an existing mpv player handle.
// Pending registrations are allowed before VideoOutput is created.
MEDIA_KIT_VIDEO_FRAME_ENHANCER_EXPORT int32_t
MediaKitVideoSetFrameEnhancer(
    int64_t handle,
    const MediaKitVideoFrameEnhancerDesc* desc);

// Remove the enhancer for an mpv player handle. Safe when none is registered.
MEDIA_KIT_VIDEO_FRAME_ENHANCER_EXPORT int32_t
MediaKitVideoClearFrameEnhancer(int64_t handle);

#ifdef __cplusplus
}  // extern "C"
#endif

#endif  // FLUTTER_PLUGIN_MEDIA_KIT_VIDEO_FRAME_ENHANCER_H_
