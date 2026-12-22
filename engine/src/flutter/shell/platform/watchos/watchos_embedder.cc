// Copyright 2026 The Flutter Authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#include "flutter/shell/platform/watchos/watchos_embedder.h"

#include "flutter/shell/platform/watchos/watchos_engine.h"

struct FlutterWatchOSEmbedder {
  FlutterWatchOSEmbedder(const FlutterEngineProcTable& api,
                         FlutterWatchOSFrameCallback on_frame,
                         FlutterWatchOSWakeCallback on_wake,
                         void* user_data)
      : engine(
            api,
            [on_frame, user_data](flutter::watchos::SoftwareFrame frame) {
              on_frame(frame.pixels.data(), frame.row_bytes, frame.height,
                       user_data);
            },
            [on_wake, user_data](uint64_t deadline) {
              on_wake(deadline, user_data);
            }) {}

  flutter::watchos::WatchOSEngine engine;
};

FlutterWatchOSEmbedder* FlutterWatchOSCreate(
    const FlutterEngineProcTable* api,
    FlutterWatchOSFrameCallback on_frame,
    FlutterWatchOSWakeCallback on_wake,
    void* user_data) {
  if (!api || !on_frame || !on_wake) {
    return nullptr;
  }
  return new FlutterWatchOSEmbedder(*api, on_frame, on_wake, user_data);
}

bool FlutterWatchOSStart(FlutterWatchOSEmbedder* embedder,
                         const char* assets_path,
                         const char* icu_data_path) {
  return embedder && assets_path && icu_data_path &&
         embedder->engine.Start(assets_path, icu_data_path);
}

bool FlutterWatchOSStop(FlutterWatchOSEmbedder* embedder) {
  return embedder && embedder->engine.Stop();
}

bool FlutterWatchOSDestroy(FlutterWatchOSEmbedder* embedder) {
  if (!embedder || !embedder->engine.Stop()) {
    return false;
  }
  delete embedder;
  return true;
}

bool FlutterWatchOSProcessTasks(FlutterWatchOSEmbedder* embedder) {
  return embedder && embedder->engine.ProcessPlatformTasks();
}

bool FlutterWatchOSSetViewport(FlutterWatchOSEmbedder* embedder,
                               size_t width,
                               size_t height,
                               double pixel_ratio) {
  return embedder && embedder->engine.SetViewport(width, height, pixel_ratio);
}

bool FlutterWatchOSTouchDown(FlutterWatchOSEmbedder* embedder,
                             double x,
                             double y) {
  return embedder && embedder->engine.TouchDown(x, y);
}

bool FlutterWatchOSTouchMove(FlutterWatchOSEmbedder* embedder,
                             double x,
                             double y) {
  return embedder && embedder->engine.TouchMove(x, y);
}

bool FlutterWatchOSTouchUp(FlutterWatchOSEmbedder* embedder,
                           double x,
                           double y) {
  return embedder && embedder->engine.TouchUp(x, y);
}

bool FlutterWatchOSTouchCancel(FlutterWatchOSEmbedder* embedder,
                               double x,
                               double y) {
  return embedder && embedder->engine.TouchCancel(x, y);
}
