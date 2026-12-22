// Copyright 2026 The Flutter Authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#ifndef FLUTTER_SHELL_PLATFORM_WATCHOS_WATCHOS_ENGINE_H_
#define FLUTTER_SHELL_PLATFORM_WATCHOS_WATCHOS_ENGINE_H_

#include <cstddef>
#include <cstdint>
#include <functional>
#include <mutex>
#include <queue>
#include <string>
#include <thread>
#include <vector>

#include "flutter/shell/platform/embedder/embedder.h"

namespace flutter::watchos {

// A copy of a software-rendered frame. The buffer uses the engine's native
// 32-bit pixel format and may have padding at the end of each row.
struct SoftwareFrame {
  std::vector<uint8_t> pixels;
  size_t row_bytes = 0;
  size_t height = 0;
};

// Experimental, platform-independent part of the watchOS embedding. The host
// must create and destroy this object on its platform thread. Public methods
// must also run on that thread, except for callbacks made by the engine.
// Callbacks must not throw exceptions through the engine's C interface.
class WatchOSEngine {
 public:
  using FrameCallback = std::function<void(SoftwareFrame)>;

  // May be called from any thread. Schedule ProcessPlatformTasks on the
  // platform thread at or after the absolute FlutterEngineGetCurrentTime
  // deadline, in nanoseconds. Do not invoke it inline. The host must cancel
  // or invalidate scheduled callbacks before destroying this object.
  using WakeCallback = std::function<void(uint64_t)>;

  WatchOSEngine(const FlutterEngineProcTable& api,
                FrameCallback frame_callback,
                WakeCallback wake_callback);
  ~WatchOSEngine();

  WatchOSEngine(const WatchOSEngine&) = delete;
  WatchOSEngine& operator=(const WatchOSEngine&) = delete;

  // The paths refer to the Flutter assets directory and ICU data file. This
  // prototype expects a compatible simulator engine and kernel assets.
  bool Start(const std::string& assets_path, const std::string& icu_data_path);
  bool Stop();

  // Processes all due platform tasks; the host owns the actual event loop.
  bool ProcessPlatformTasks();

  // Dimensions are physical pixels. Touch coordinates are logical pixels.
  bool SetViewport(size_t width, size_t height, double pixel_ratio);
  bool TouchDown(double x, double y);
  bool TouchMove(double x, double y);
  bool TouchUp(double x, double y);
  bool TouchCancel(double x, double y);

 private:
  struct PendingTask {
    FlutterTask task;
    uint64_t target_time;
    uint64_t order;
  };

  struct PendingTaskLater {
    bool operator()(const PendingTask& left, const PendingTask& right) const;
  };

  static bool PresentFrame(void* user_data,
                           const void* allocation,
                           size_t row_bytes,
                           size_t height);
  static bool RunsOnPlatformThread(void* user_data);
  static void PostPlatformTask(FlutterTask task,
                               uint64_t target_time,
                               void* user_data);

  bool IsPlatformThread() const;
  bool SendTouch(FlutterPointerPhase phase, double x, double y);
  void ClearTasks();

  const FlutterEngineProcTable api_;
  const FrameCallback frame_callback_;
  const WakeCallback wake_callback_;
  const std::thread::id platform_thread_;

  FlutterEngine engine_ = nullptr;
  FlutterTaskRunnerDescription platform_task_runner_ = {};
  FlutterCustomTaskRunners custom_task_runners_ = {};
  std::mutex task_mutex_;
  std::priority_queue<PendingTask, std::vector<PendingTask>, PendingTaskLater>
      pending_tasks_;
  uint64_t next_task_order_ = 0;
  double pixel_ratio_ = 0;
  bool touch_down_ = false;
};

}  // namespace flutter::watchos

#endif  // FLUTTER_SHELL_PLATFORM_WATCHOS_WATCHOS_ENGINE_H_
