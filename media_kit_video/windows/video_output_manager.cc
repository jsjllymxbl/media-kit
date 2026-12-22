// This file is a part of media_kit
// (https://github.com/media-kit/media-kit).
//
// Copyright © 2021 & onwards, Hitesh Kumar Saini <saini123hitesh@gmail.com>.
// All rights reserved.
// Use of this source code is governed by MIT license that can be found in the
// LICENSE file.

#include "video_output_manager.h"

#include <future>

VideoOutputManager::VideoOutputManager(
    flutter::TextureRegistrar* registrar,
    Microsoft::WRL::ComPtr<IDXGIAdapter> adapter)
    : adapter_(std::move(adapter)), registrar_(registrar) {}

void VideoOutputManager::Create(
    int64_t handle,
    VideoOutputConfiguration configuration,
    std::function<void(int64_t, int64_t, int64_t)> texture_update_callback,
    std::function<void(std::string)> completion) {
  operations_->Post([=]() {
    try {
      if (video_outputs_.find(handle) == video_outputs_.end()) {
        auto instance = std::make_unique<VideoOutput>(
            handle, configuration, registrar_, thread_pool_.get(),
            &shutting_down_, adapter_.Get());
        instance->SetTextureUpdateCallback(texture_update_callback);
        const auto pending = pending_enhancers_.find(handle);
        if (pending != pending_enhancers_.end()) {
          instance->SetFrameEnhancer(std::move(pending->second));
          pending_enhancers_.erase(pending);
        }
        video_outputs_.insert(std::make_pair(handle, std::move(instance)));
      }
      completion("");
    } catch (const std::exception& error) {
      completion(error.what());
    }
  });
}

void VideoOutputManager::SetSize(int64_t handle,
                                 std::optional<int64_t> width,
                                 std::optional<int64_t> height) {
  operations_->Post([=]() {
    if (video_outputs_.find(handle) != video_outputs_.end()) {
      video_outputs_[handle]->SetSize(width, height);
    }
  });
}

void VideoOutputManager::Dispose(int64_t handle,
                                 std::function<void()> completion) {
  operations_->Post([=]() {
    if (video_outputs_.find(handle) != video_outputs_.end()) {
      video_outputs_.erase(handle);
    }
    pending_enhancers_.erase(handle);
    completion();
  });
}

int32_t VideoOutputManager::SetFrameEnhancer(
    int64_t handle,
    std::shared_ptr<VideoFrameEnhancer> enhancer) {
  if (!operations_) {
    return MEDIA_KIT_VIDEO_ENHANCER_UNSUPPORTED;
  }
  auto promise = std::make_shared<std::promise<int32_t>>();
  auto future = promise->get_future();
  operations_->Post([this, handle, enhancer = std::move(enhancer),
                     promise]() mutable {
    const auto output = video_outputs_.find(handle);
    if (output != video_outputs_.end()) {
      output->second->SetFrameEnhancer(std::move(enhancer));
      pending_enhancers_.erase(handle);
    } else {
      pending_enhancers_[handle] = std::move(enhancer);
    }
    promise->set_value(MEDIA_KIT_VIDEO_ENHANCER_OK);
  });
  return future.get();
}

int32_t VideoOutputManager::ClearFrameEnhancer(int64_t handle) {
  if (!operations_) {
    return MEDIA_KIT_VIDEO_ENHANCER_UNSUPPORTED;
  }
  auto promise = std::make_shared<std::promise<int32_t>>();
  auto future = promise->get_future();
  operations_->Post([this, handle, promise]() {
    const auto output = video_outputs_.find(handle);
    if (output != video_outputs_.end()) {
      output->second->SetFrameEnhancer(nullptr);
    }
    pending_enhancers_.erase(handle);
    promise->set_value(MEDIA_KIT_VIDEO_ENHANCER_OK);
  });
  return future.get();
}

VideoOutputManager::~VideoOutputManager() {
  // The engine can finish unregister callbacks after this destructor returns.
  // Each callback retains its own resources.
  shutting_down_ = true;
  // Join the control worker before accessing its output map.
  operations_.reset();
  // Each output releases its resources in its destructor.
  video_outputs_.clear();
  pending_enhancers_.clear();
}
