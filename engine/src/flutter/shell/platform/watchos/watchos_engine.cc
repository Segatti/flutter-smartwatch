// Copyright 2026 The Flutter Authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#include "flutter/shell/platform/watchos/watchos_engine.h"

#include <cmath>
#include <cstring>
#include <exception>
#include <limits>
#include <utility>

namespace flutter::watchos {

WatchOSEngine::WatchOSEngine(const FlutterEngineProcTable& api,
                             FrameCallback frame_callback,
                             WakeCallback wake_callback)
    : api_(api),
      frame_callback_(std::move(frame_callback)),
      wake_callback_(std::move(wake_callback)),
      platform_thread_(std::this_thread::get_id()) {
  // All engines sharing this platform thread must use the same runner ID.
  static thread_local int platform_thread_token;
  platform_task_runner_.struct_size = sizeof(platform_task_runner_);
  platform_task_runner_.user_data = this;
  platform_task_runner_.runs_task_on_current_thread_callback =
      RunsOnPlatformThread;
  platform_task_runner_.post_task_callback = PostPlatformTask;
  platform_task_runner_.identifier =
      reinterpret_cast<size_t>(&platform_thread_token);

  custom_task_runners_.struct_size = sizeof(custom_task_runners_);
  custom_task_runners_.platform_task_runner = &platform_task_runner_;
}

WatchOSEngine::~WatchOSEngine() {
  if (engine_ && (!IsPlatformThread() || api_.Shutdown(engine_) != kSuccess)) {
    // Destroying the callback context while the engine may still use it is
    // unsafe. The host must stop the engine successfully on its platform
    // thread.
    std::terminate();
  }
}

bool WatchOSEngine::Start(const std::string& assets_path,
                          const std::string& icu_data_path) {
  if (!IsPlatformThread() || engine_ || assets_path.empty() ||
      icu_data_path.empty() || !frame_callback_ || !wake_callback_ ||
      api_.struct_size < sizeof(FlutterEngineProcTable) || !api_.Initialize ||
      !api_.RunInitialized || !api_.Shutdown || !api_.RunTask ||
      !api_.GetCurrentTime || !api_.SendWindowMetricsEvent ||
      !api_.SendPointerEvent) {
    return false;
  }

  FlutterRendererConfig renderer = {};
  renderer.type = kSoftware;
  renderer.software.struct_size = sizeof(FlutterSoftwareRendererConfig);
  renderer.software.surface_present_callback = PresentFrame;

  FlutterProjectArgs args = {};
  args.struct_size = sizeof(FlutterProjectArgs);
  args.assets_path = assets_path.c_str();
  args.icu_data_path = icu_data_path.c_str();
  args.custom_task_runners = &custom_task_runners_;

  if (api_.Initialize(FLUTTER_ENGINE_VERSION, &renderer, &args, this,
                      &engine_) != kSuccess ||
      !engine_) {
    engine_ = nullptr;
    return false;
  }
  if (api_.RunInitialized(engine_) != kSuccess) {
    Stop();
    return false;
  }
  return true;
}

bool WatchOSEngine::Stop() {
  if (!IsPlatformThread()) {
    return false;
  }
  if (!engine_) {
    return true;
  }
  if (api_.Shutdown(engine_) != kSuccess) {
    return false;
  }
  engine_ = nullptr;
  pixel_ratio_ = 0;
  touch_down_ = false;
  ClearTasks();
  return true;
}

bool WatchOSEngine::ProcessPlatformTasks() {
  if (!IsPlatformThread() || !engine_) {
    return false;
  }
  while (true) {
    FlutterTask task = {};
    {
      std::lock_guard<std::mutex> lock(task_mutex_);
      if (pending_tasks_.empty() ||
          pending_tasks_.top().target_time > api_.GetCurrentTime()) {
        return true;
      }
      task = pending_tasks_.top().task;
      pending_tasks_.pop();
    }
    if (api_.RunTask(engine_, &task) != kSuccess) {
      return false;
    }
  }
}

bool WatchOSEngine::SetViewport(size_t width,
                                size_t height,
                                double pixel_ratio) {
  if (!IsPlatformThread() || !engine_ || width == 0 || height == 0 ||
      !std::isfinite(pixel_ratio) || pixel_ratio <= 0) {
    return false;
  }
  FlutterWindowMetricsEvent event = {};
  event.struct_size = sizeof(event);
  event.width = width;
  event.height = height;
  event.pixel_ratio = pixel_ratio;
  if (api_.SendWindowMetricsEvent(engine_, &event) != kSuccess) {
    return false;
  }
  pixel_ratio_ = pixel_ratio;
  return true;
}

bool WatchOSEngine::TouchDown(double x, double y) {
  return SendTouch(kDown, x, y);
}

bool WatchOSEngine::TouchMove(double x, double y) {
  return SendTouch(kMove, x, y);
}

bool WatchOSEngine::TouchUp(double x, double y) {
  return SendTouch(kUp, x, y);
}

bool WatchOSEngine::TouchCancel(double x, double y) {
  return SendTouch(kCancel, x, y);
}

bool WatchOSEngine::SendTouch(FlutterPointerPhase phase, double x, double y) {
  if (!IsPlatformThread() || !engine_ || pixel_ratio_ <= 0 ||
      !std::isfinite(x) || !std::isfinite(y) ||
      !std::isfinite(x * pixel_ratio_) || !std::isfinite(y * pixel_ratio_) ||
      (phase == kDown ? touch_down_ : !touch_down_)) {
    return false;
  }

  FlutterPointerEvent event = {};
  event.struct_size = sizeof(event);
  event.timestamp = api_.GetCurrentTime() / 1000;
  event.x = x * pixel_ratio_;
  event.y = y * pixel_ratio_;
  event.device = 1;
  event.device_kind = kFlutterPointerDeviceKindTouch;

  FlutterPointerEvent events[2] = {event, event};
  size_t count = 1;
  if (phase == kDown) {
    events[0].phase = kAdd;
    events[1].phase = kDown;
    events[1].buttons = kFlutterPointerButtonMousePrimary;
    count = 2;
  } else if (phase == kUp || phase == kCancel) {
    events[0].phase = phase;
    events[1].phase = kRemove;
    count = 2;
  } else {
    events[0].phase = phase;
    events[0].buttons = kFlutterPointerButtonMousePrimary;
  }
  if (api_.SendPointerEvent(engine_, events, count) != kSuccess) {
    return false;
  }
  touch_down_ = phase == kDown || phase == kMove;
  return true;
}

bool WatchOSEngine::PresentFrame(void* user_data,
                                 const void* allocation,
                                 size_t row_bytes,
                                 size_t height) {
  if (!user_data || !allocation || row_bytes == 0 || row_bytes % 4 != 0 ||
      height == 0 || height > std::numeric_limits<size_t>::max() / row_bytes) {
    return false;
  }
  auto* self = static_cast<WatchOSEngine*>(user_data);
  SoftwareFrame frame;
  frame.row_bytes = row_bytes;
  frame.height = height;
  frame.pixels.resize(row_bytes * height);
  std::memcpy(frame.pixels.data(), allocation, frame.pixels.size());
  self->frame_callback_(std::move(frame));
  return true;
}

bool WatchOSEngine::RunsOnPlatformThread(void* user_data) {
  return static_cast<WatchOSEngine*>(user_data)->IsPlatformThread();
}

void WatchOSEngine::PostPlatformTask(FlutterTask task,
                                     uint64_t target_time,
                                     void* user_data) {
  auto* self = static_cast<WatchOSEngine*>(user_data);
  {
    std::lock_guard<std::mutex> lock(self->task_mutex_);
    self->pending_tasks_.push({task, target_time, self->next_task_order_++});
  }
  self->wake_callback_(target_time);
}

bool WatchOSEngine::PendingTaskLater::operator()(
    const PendingTask& left,
    const PendingTask& right) const {
  if (left.target_time != right.target_time) {
    return left.target_time > right.target_time;
  }
  return left.order > right.order;
}

bool WatchOSEngine::IsPlatformThread() const {
  return std::this_thread::get_id() == platform_thread_;
}

void WatchOSEngine::ClearTasks() {
  std::lock_guard<std::mutex> lock(task_mutex_);
  pending_tasks_ = {};
}

}  // namespace flutter::watchos
