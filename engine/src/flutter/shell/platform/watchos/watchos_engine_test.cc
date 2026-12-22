// Copyright 2026 The Flutter Authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#include "flutter/shell/platform/watchos/watchos_engine.h"
#include "flutter/shell/platform/watchos/watchos_embedder.h"

#include <cstdlib>
#include <iostream>
#include <limits>
#include <mutex>
#include <thread>
#include <utility>
#include <vector>

namespace {

using flutter::watchos::SoftwareFrame;
using flutter::watchos::WatchOSEngine;

#define CHECK(condition)                                          \
  do {                                                            \
    if (!(condition)) {                                           \
      std::cerr << __FILE__ << ':' << __LINE__ << ": " #condition \
                << std::endl;                                     \
      std::exit(1);                                               \
    }                                                             \
  } while (false)

struct FakeEngine {
  FlutterRendererConfig renderer = {};
  FlutterTaskRunnerDescription task_runner = {};
  FlutterWindowMetricsEvent metrics = {};
  std::vector<FlutterPointerEvent> pointers;
  std::vector<uint64_t> tasks_run;
  void* user_data = nullptr;
  std::string assets_path;
  std::string icu_path;
  uint64_t now = 0;
  bool fail_initialize = false;
  bool fail_run = false;
  bool fail_shutdown = false;
  bool fail_metrics = false;
  bool fail_pointer = false;
  int shutdown_count = 0;
};

FakeEngine* fake = nullptr;

FlutterEngineResult Initialize(size_t version,
                               const FlutterRendererConfig* renderer,
                               const FlutterProjectArgs* args,
                               void* user_data,
                               FlutterEngine* engine_out) {
  CHECK(version == FLUTTER_ENGINE_VERSION);
  CHECK(args->struct_size == sizeof(FlutterProjectArgs));
  CHECK(args->custom_task_runners != nullptr);
  CHECK(args->custom_task_runners->struct_size ==
        sizeof(FlutterCustomTaskRunners));
  fake->renderer = *renderer;
  fake->task_runner = *args->custom_task_runners->platform_task_runner;
  fake->user_data = user_data;
  fake->assets_path = args->assets_path;
  fake->icu_path = args->icu_data_path;
  if (fake->fail_initialize) {
    return kInvalidArguments;
  }
  *engine_out = reinterpret_cast<FlutterEngine>(fake);
  return kSuccess;
}

FlutterEngineResult RunInitialized(FlutterEngine engine) {
  CHECK(engine == reinterpret_cast<FlutterEngine>(fake));
  return fake->fail_run ? kInternalInconsistency : kSuccess;
}

FlutterEngineResult Shutdown(FlutterEngine engine) {
  CHECK(engine == reinterpret_cast<FlutterEngine>(fake));
  fake->shutdown_count++;
  return fake->fail_shutdown ? kInternalInconsistency : kSuccess;
}

FlutterEngineResult SendMetrics(FlutterEngine engine,
                                const FlutterWindowMetricsEvent* event) {
  CHECK(engine == reinterpret_cast<FlutterEngine>(fake));
  CHECK(event->struct_size == sizeof(FlutterWindowMetricsEvent));
  if (fake->fail_metrics) {
    return kInternalInconsistency;
  }
  fake->metrics = *event;
  return kSuccess;
}

FlutterEngineResult SendPointers(FlutterEngine engine,
                                 const FlutterPointerEvent* events,
                                 size_t count) {
  CHECK(engine == reinterpret_cast<FlutterEngine>(fake));
  if (fake->fail_pointer) {
    return kInternalInconsistency;
  }
  fake->pointers.insert(fake->pointers.end(), events, events + count);
  return kSuccess;
}

FlutterEngineResult RunTask(FlutterEngine engine, const FlutterTask* task) {
  CHECK(engine == reinterpret_cast<FlutterEngine>(fake));
  fake->tasks_run.push_back(task->task);
  return kSuccess;
}

uint64_t CurrentTime() {
  return fake->now;
}

FlutterEngineProcTable MakeApi() {
  FlutterEngineProcTable api = {};
  api.struct_size = sizeof(api);
  api.Initialize = Initialize;
  api.RunInitialized = RunInitialized;
  api.Shutdown = Shutdown;
  api.SendWindowMetricsEvent = SendMetrics;
  api.SendPointerEvent = SendPointers;
  api.RunTask = RunTask;
  api.GetCurrentTime = CurrentTime;
  return api;
}

void TestLifecycle() {
  FakeEngine state;
  fake = &state;
  FlutterEngineProcTable incomplete_api = MakeApi();
  incomplete_api.RunTask = nullptr;
  WatchOSEngine incomplete(
      incomplete_api, [](SoftwareFrame) {}, [](uint64_t) {});
  CHECK(!incomplete.Start("assets", "icu.dat"));
  WatchOSEngine engine(MakeApi(), [](SoftwareFrame) {}, [](uint64_t) {});
  CHECK(!engine.Start("", "icu.dat"));
  state.fail_initialize = true;
  CHECK(!engine.Start("assets", "icu.dat"));
  CHECK(state.shutdown_count == 0);
  state.fail_initialize = false;
  state.fail_run = true;
  CHECK(!engine.Start("assets", "icu.dat"));
  CHECK(state.shutdown_count == 1);
  state.fail_run = false;
  CHECK(engine.Start("assets", "icu.dat"));
  CHECK(!engine.Start("assets", "icu.dat"));
  CHECK(state.assets_path == "assets");
  CHECK(state.icu_path == "icu.dat");
  CHECK(state.renderer.type == kSoftware);
  CHECK(state.renderer.software.struct_size ==
        sizeof(FlutterSoftwareRendererConfig));
  CHECK(state.task_runner.runs_task_on_current_thread_callback(
      state.task_runner.user_data));
  const size_t runner_id = state.task_runner.identifier;
  state.fail_shutdown = true;
  CHECK(!engine.Stop());
  CHECK(!engine.Start("assets", "icu.dat"));
  state.fail_shutdown = false;
  CHECK(engine.Stop());
  CHECK(engine.Stop());
  CHECK(state.shutdown_count == 3);
  WatchOSEngine second(MakeApi(), [](SoftwareFrame) {}, [](uint64_t) {});
  CHECK(second.Start("assets", "icu.dat"));
  CHECK(state.task_runner.identifier == runner_id);
  CHECK(second.Stop());
}

void TestFrames() {
  FakeEngine state;
  fake = &state;
  std::vector<SoftwareFrame> frames;
  WatchOSEngine engine(
      MakeApi(),
      [&](SoftwareFrame frame) { frames.push_back(std::move(frame)); },
      [](uint64_t) {});
  CHECK(engine.Start("assets", "icu.dat"));
  uint8_t pixels[16] = {1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11, 12, 13, 14, 15, 16};
  const auto present = state.renderer.software.surface_present_callback;
  CHECK(present(state.user_data, pixels, 8, 2));
  pixels[0] = 99;
  CHECK(frames.size() == 1);
  CHECK(frames[0].row_bytes == 8);
  CHECK(frames[0].height == 2);
  CHECK(frames[0].pixels.size() == 16);
  CHECK(frames[0].pixels[0] == 1);
  CHECK(frames[0].pixels[15] == 16);
  std::thread render_thread(
      [&] { CHECK(present(state.user_data, pixels, 8, 2)); });
  render_thread.join();
  CHECK(frames.size() == 2);
  CHECK(frames[1].pixels[0] == 99);
  CHECK(!present(state.user_data, nullptr, 8, 2));
  CHECK(!present(state.user_data, pixels, 3, 2));
  CHECK(!present(state.user_data, pixels, 8, 0));
  CHECK(!present(state.user_data, pixels,
                 std::numeric_limits<size_t>::max() - 3, 2));
  CHECK(engine.Stop());
}

void TestPlatformTasks() {
  FakeEngine state;
  fake = &state;
  std::mutex wake_mutex;
  std::vector<uint64_t> wake_times;
  WatchOSEngine engine(
      MakeApi(), [](SoftwareFrame) {},
      [&](uint64_t deadline) {
        std::lock_guard<std::mutex> lock(wake_mutex);
        wake_times.push_back(deadline);
      });
  CHECK(engine.Start("assets", "icu.dat"));
  bool wrong_thread_runs_tasks = true;
  bool wrong_thread_processes_tasks = true;
  std::thread worker([&] {
    wrong_thread_runs_tasks =
        state.task_runner.runs_task_on_current_thread_callback(
            state.task_runner.user_data);
    wrong_thread_processes_tasks = engine.ProcessPlatformTasks();
    state.task_runner.post_task_callback({nullptr, 1}, 20,
                                         state.task_runner.user_data);
    state.task_runner.post_task_callback({nullptr, 2}, 10,
                                         state.task_runner.user_data);
    state.task_runner.post_task_callback({nullptr, 3}, 10,
                                         state.task_runner.user_data);
  });
  worker.join();
  CHECK(!wrong_thread_runs_tasks);
  CHECK(!wrong_thread_processes_tasks);
  CHECK((wake_times == std::vector<uint64_t>{20, 10, 10}));
  state.now = 9;
  CHECK(engine.ProcessPlatformTasks());
  CHECK(state.tasks_run.empty());
  state.now = 10;
  CHECK(engine.ProcessPlatformTasks());
  CHECK((state.tasks_run == std::vector<uint64_t>{2, 3}));
  state.now = 20;
  CHECK(engine.ProcessPlatformTasks());
  CHECK((state.tasks_run == std::vector<uint64_t>{2, 3, 1}));
  state.task_runner.post_task_callback({nullptr, 4}, 100,
                                       state.task_runner.user_data);
  CHECK(engine.Stop());
  CHECK(!engine.ProcessPlatformTasks());
  CHECK(engine.Start("assets", "icu.dat"));
  state.now = 100;
  CHECK(engine.ProcessPlatformTasks());
  CHECK((state.tasks_run == std::vector<uint64_t>{2, 3, 1}));
  CHECK(engine.Stop());
}

void TestViewportAndTouches() {
  FakeEngine state;
  fake = &state;
  WatchOSEngine engine(MakeApi(), [](SoftwareFrame) {}, [](uint64_t) {});
  CHECK(engine.Start("assets", "icu.dat"));
  CHECK(!engine.TouchDown(1, 1));
  CHECK(!engine.SetViewport(0, 200, 2));
  CHECK(
      !engine.SetViewport(200, 200, std::numeric_limits<double>::quiet_NaN()));
  state.fail_metrics = true;
  CHECK(!engine.SetViewport(200, 200, 2));
  CHECK(!engine.TouchDown(1, 1));
  state.fail_metrics = false;
  CHECK(engine.SetViewport(200, 220, 2));
  CHECK(state.metrics.width == 200);
  CHECK(state.metrics.height == 220);
  CHECK(state.metrics.pixel_ratio == 2);
  CHECK(!engine.TouchMove(1, 1));
  CHECK(!engine.TouchDown(std::numeric_limits<double>::infinity(), 1));
  state.now = 5000000;
  state.fail_pointer = true;
  CHECK(!engine.TouchDown(3.5, 4));
  state.fail_pointer = false;
  CHECK(engine.TouchDown(3.5, 4));
  CHECK(!engine.TouchDown(3.5, 4));
  CHECK(engine.TouchMove(4, 5));
  CHECK(engine.TouchUp(4, 5));
  CHECK(!engine.TouchUp(4, 5));
  CHECK(state.pointers.size() == 5);
  CHECK(state.pointers[0].phase == kAdd);
  CHECK(state.pointers[1].phase == kDown);
  CHECK(state.pointers[2].phase == kMove);
  CHECK(state.pointers[3].phase == kUp);
  CHECK(state.pointers[4].phase == kRemove);
  CHECK(state.pointers[1].x == 7);
  CHECK(state.pointers[1].y == 8);
  CHECK(state.pointers[1].timestamp == 5000);
  CHECK(state.pointers[1].device_kind == kFlutterPointerDeviceKindTouch);
  CHECK(state.pointers[1].buttons == kFlutterPointerButtonMousePrimary);
  CHECK(state.pointers[3].buttons == 0);
  CHECK(engine.TouchDown(1, 1));
  CHECK(engine.TouchCancel(1, 1));
  CHECK(state.pointers[7].phase == kCancel);
  CHECK(state.pointers[8].phase == kRemove);
  CHECK(engine.Stop());
}

struct HostCapture {
  std::vector<uint8_t> pixels;
  std::vector<uint64_t> deadlines;
};

void CaptureFrame(const uint8_t* pixels,
                  size_t row_bytes,
                  size_t height,
                  void* user_data) {
  auto* capture = static_cast<HostCapture*>(user_data);
  capture->pixels.assign(pixels, pixels + row_bytes * height);
}

void WakeHost(uint64_t deadline, void* user_data) {
  static_cast<HostCapture*>(user_data)->deadlines.push_back(deadline);
}

void TestCInterface() {
  FakeEngine state;
  fake = &state;
  HostCapture capture;
  const FlutterEngineProcTable api = MakeApi();
  CHECK(!FlutterWatchOSCreate(nullptr, CaptureFrame, WakeHost, &capture));
  CHECK(!FlutterWatchOSCreate(&api, nullptr, WakeHost, &capture));
  CHECK(!FlutterWatchOSStart(nullptr, "assets", "icu.dat"));
  FlutterWatchOSEmbedder* host =
      FlutterWatchOSCreate(&api, CaptureFrame, WakeHost, &capture);
  CHECK(host);
  CHECK(!FlutterWatchOSStart(host, nullptr, "icu.dat"));
  CHECK(FlutterWatchOSStart(host, "assets", "icu.dat"));
  CHECK(FlutterWatchOSSetViewport(host, 200, 200, 2));
  CHECK(FlutterWatchOSTouchDown(host, 5, 6));
  CHECK(FlutterWatchOSTouchMove(host, 6, 7));
  CHECK(FlutterWatchOSTouchUp(host, 6, 7));
  CHECK(FlutterWatchOSTouchDown(host, 1, 1));
  CHECK(FlutterWatchOSTouchCancel(host, 1, 1));

  uint8_t pixels[] = {1, 2, 3, 4};
  CHECK(state.renderer.software.surface_present_callback(state.user_data,
                                                         pixels, 4, 1));
  pixels[0] = 9;
  CHECK((capture.pixels == std::vector<uint8_t>{1, 2, 3, 4}));
  state.task_runner.post_task_callback({nullptr, 42}, 50,
                                       state.task_runner.user_data);
  CHECK((capture.deadlines == std::vector<uint64_t>{50}));
  state.now = 50;
  CHECK(FlutterWatchOSProcessTasks(host));
  CHECK((state.tasks_run == std::vector<uint64_t>{42}));

  bool wrong_thread_destroyed = true;
  std::thread worker(
      [&] { wrong_thread_destroyed = FlutterWatchOSDestroy(host); });
  worker.join();
  CHECK(!wrong_thread_destroyed);
  CHECK(FlutterWatchOSStop(host));
  CHECK(FlutterWatchOSDestroy(host));
  CHECK(state.shutdown_count == 1);
}

}  // namespace

int main() {
  TestLifecycle();
  TestFrames();
  TestPlatformTasks();
  TestViewportAndTouches();
  TestCInterface();
  std::cout << "watchOS embedding tests passed" << std::endl;
}
