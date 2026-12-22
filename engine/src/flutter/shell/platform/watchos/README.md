# Experimental watchOS embedding

This directory contains an initial embedding core built on Flutter's public C
embedder API. It is not a working watchOS port: the watchOS engine binary,
toolchain, SwiftUI host, application template, platform channels, accessibility
and device support are not implemented. `flutter create --platforms=watchos`
continues to report that the platform is unavailable.

The core selects software rendering, copies engine-owned frame buffers, forwards
viewport metrics and single-touch events, and queues engine tasks for a
host-provided platform-thread event loop. `watchos_embedder.h` exposes a C
interface for a future native host. The caller obtains a proc table using
`FlutterEngineGetProcAddresses` from a compatible engine build.

The host must construct and use the embedding on its platform thread. A wake
callback can arrive on any thread; it must schedule `FlutterWatchOSProcessTasks`
on the platform thread at or after the supplied absolute deadline, using the
`FlutterEngineGetCurrentTime` clock. It must never process tasks inline, and it
must invalidate scheduled callbacks before destroying the embedding or its
callback context. Frame callbacks run on the rendering thread: copy their pixels
before returning or scheduling UI updates. Viewport dimensions are physical
pixels; touch coordinates are logical pixels. The software callback provides
row stride and height but no explicit frame width, so a host must account for
viewport changes and possible row padding when presenting a frame.

## Portable tests

From the Flutter repository root, compile and run the fake-engine tests without
an Apple SDK:

```sh
g++ -std=c++17 -Wall -Wextra -Werror -pedantic -pthread -Iengine/src \
  engine/src/flutter/shell/platform/watchos/watchos_engine.cc \
  engine/src/flutter/shell/platform/watchos/watchos_embedder.cc \
  engine/src/flutter/shell/platform/watchos/watchos_engine_test.cc \
  -o /tmp/flutter_watchos_engine_test
/tmp/flutter_watchos_engine_test
```

These tests exercise the adapter against a fake proc table, not a Flutter engine
or watchOS. The optional GN targets have not yet been validated with a watchOS
toolchain. The next platform milestone requires an engine build targeting the
watchOS simulator and a native host that presents frames and services tasks.
