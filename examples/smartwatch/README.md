# Smartwatch demonstration

This standalone Flutter counter is designed for small watch displays. The
current implementation can generate an Android project for Wear OS. watchOS
support is not implemented in this checkout.

From the repository root, create a Wear OS project and copy this example's
`lib/main.dart` into it:

```sh
bin/flutter-dev create --project-name=smartwatch_demo --platforms=wearos my_watch_app
cp examples/smartwatch/lib/main.dart my_watch_app/lib/main.dart
cp examples/smartwatch/test/widget_test.dart my_watch_app/test/widget_test.dart
cd my_watch_app
../bin/flutter run
```

Run on a configured Wear OS emulator or device. The generated Android app is
marked as standalone and does not require a phone app. The `wearos` target is
for app templates and uses its own Android project; it cannot be combined
with `android` in one `flutter create` invocation. `flutter-dev` runs the tool
from this checkout's source, including uncommitted changes.

To test the demonstration's layouts and interaction without a watch, run
`../../bin/flutter test` from `examples/smartwatch`.

## watchOS with FlutterWatch

This checkout cannot build watchOS apps itself. The separate
[FlutterWatch](https://github.com/flutterwatch/flutter-watchos) toolchain can
build this same Dart example for a watchOS simulator using its own pinned
Flutter SDK and prebuilt engine. Its simulator toolchain requires an Apple
Silicon Mac with Xcode; it cannot run on an Intel Mac. The simulator engine is
available without an account; physical-device and release engines require a
FlutterWatch account. See its [setup guide](https://github.com/flutterwatch/flutter-watchos/blob/main/doc/get-started.md).

For an Intel Mac, the manual **Smartwatch watchOS demo** GitHub Actions
workflow can run on a GitHub-hosted Apple Silicon Mac. Add the workflow to the
default branch of a repository where you can run Actions; then choose the
workflow under Actions and select the branch to run. If GitHub cannot provide
a `macos-26` runner, choose `macos-15` as the runner input; that image uses
Xcode 26.3 for watchOS. The workflow checks out FlutterWatch at commit
`8ac2b2f972aed0fac9201a56c86b535312b46609`, creates a temporary watchOS app,
copies this example, runs its widget tests, and attempts a simulator build and
launch. It requires an available watchOS simulator runtime on the runner and
has not yet been verified in GitHub Actions. It does not build for a physical
watch or publish an app.
