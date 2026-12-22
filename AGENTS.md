# Repository Guidelines

## Project Structure & Module Organization

- `packages/` contains Dart packages, including framework code in
  `packages/flutter/lib/` and its tests in `packages/flutter/test/`.
- `engine/` contains the Flutter engine and its native code; `dev/` holds
  development tools, integration tests, benchmarks, and DeviceLab tasks.
- `examples/` contains runnable apps and their assets, such as
  `examples/image_list/images/`. Contributor guides live in `docs/`.

## Build, Test, and Development Commands

Run commands from the repository root unless stated otherwise. Use this
checkout's `bin/flutter` to avoid mixing SDK versions.

- `bin/flutter update-packages` fetches dependencies across the repository.
- `bin/flutter test packages/flutter/test/foundation/assertions_test.dart`
  runs one framework test; replace the path to run a different file or directory.
- `bin/flutter analyze --flutter-repo` analyzes the repository.
- `bin/dart format path/to/file.dart` formats changed Dart code.
- From `examples/hello_world/`, run `../../bin/flutter run` on a connected
  device or emulator.

For prerequisites and engine builds, see the [framework setup](docs/contributing/Setting-up-the-Framework-development-environment.md)
and [engine setup](docs/engine/contributing/Setting-up-the-Engine-development-environment.md)
guides.

## Coding Style & Naming Conventions

Follow the [Flutter style guide](docs/contributing/Style-guide-for-Flutter-repo.md).
Use `dart format` for Dart indentation and formatting; CI enforces it. Use
`UpperCamelCase` for types, `lowerCamelCase` for members, and `snake_case.dart`
for filenames. Format engine C, C++, and Objective-C with the repository's
`clang-format` and avoid trailing whitespace.

## Testing Guidelines

Place Dart unit and widget tests in the relevant package's `test/` directory,
using the `*_test.dart` suffix and `flutter_test` where appropriate. Add tests
for changed behavior and aim to cover new code; consult
[testing guidance](docs/contributing/testing/Running-and-writing-tests.md) for
specialized suites and documented exemptions.

## Commit & Pull Request Guidelines

Write informative commit subjects describing the change; recent commits often
use a component prefix such as `[flutter_tools]`. Explain the problem and
solution in the commit body when useful. Complete the
[PR template](.github/PULL_REQUEST_TEMPLATE.md): describe what and why, link an
issue unless the change is trivial, include screenshots when helpful, and
report tests. Sign the CLA and follow [tree hygiene](docs/contributing/Tree-hygiene.md)
and the [AI contribution policy](CONTRIBUTING.ai.md); review and understand
any AI-assisted changes before requesting review.
