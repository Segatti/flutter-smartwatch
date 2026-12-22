// Copyright 2026 The Flutter Authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#ifndef FLUTTER_SHELL_PLATFORM_WATCHOS_WATCHOS_EMBEDDER_H_
#define FLUTTER_SHELL_PLATFORM_WATCHOS_WATCHOS_EMBEDDER_H_

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#include "flutter/shell/platform/embedder/embedder.h"

#ifdef __cplusplus
extern "C" {
#endif

typedef struct FlutterWatchOSEmbedder FlutterWatchOSEmbedder;

// Called on the engine's rendering thread. Pixels are owned by the embedding
// and are valid only until this callback returns; copy them before dispatching
// to another thread. The buffer has row_bytes * height bytes in the engine's
// native 32-bit premultiplied format. Row padding may be present.
typedef void (*FlutterWatchOSFrameCallback)(const uint8_t* pixels,
                                            size_t row_bytes,
                                            size_t height,
                                            void* user_data);

// Called from any thread. Schedule FlutterWatchOSProcessTasks on the platform
// thread at or after target_time_nanos, using the FlutterEngineGetCurrentTime
// clock. Do not process tasks inline. Scheduled callbacks must be invalidated
// before the embedding or user_data is destroyed.
typedef void (*FlutterWatchOSWakeCallback)(uint64_t target_time_nanos,
                                           void* user_data);

// Populate api using FlutterEngineGetProcAddresses before calling Create.
// All functions other than the callbacks must be called on the creating
// platform thread. Callbacks must not throw across the C ABI.
FlutterWatchOSEmbedder* FlutterWatchOSCreate(
    const FlutterEngineProcTable* api,
    FlutterWatchOSFrameCallback on_frame,
    FlutterWatchOSWakeCallback on_wake,
    void* user_data);

bool FlutterWatchOSStart(FlutterWatchOSEmbedder* embedder,
                         const char* assets_path,
                         const char* icu_data_path);
bool FlutterWatchOSStop(FlutterWatchOSEmbedder* embedder);
// Returns false without destroying the object if stopping the engine fails.
bool FlutterWatchOSDestroy(FlutterWatchOSEmbedder* embedder);
bool FlutterWatchOSProcessTasks(FlutterWatchOSEmbedder* embedder);
bool FlutterWatchOSSetViewport(FlutterWatchOSEmbedder* embedder,
                               size_t width,
                               size_t height,
                               double pixel_ratio);
bool FlutterWatchOSTouchDown(FlutterWatchOSEmbedder* embedder,
                             double x,
                             double y);
bool FlutterWatchOSTouchMove(FlutterWatchOSEmbedder* embedder,
                             double x,
                             double y);
bool FlutterWatchOSTouchUp(FlutterWatchOSEmbedder* embedder,
                           double x,
                           double y);
bool FlutterWatchOSTouchCancel(FlutterWatchOSEmbedder* embedder,
                               double x,
                               double y);

#ifdef __cplusplus
}  // extern "C"
#endif

#endif  // FLUTTER_SHELL_PLATFORM_WATCHOS_WATCHOS_EMBEDDER_H_
