// Copyright 2014 The Flutter Authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

import 'package:flutter/widgets.dart';
import 'package:flutter_test/flutter_test.dart';
import 'package:smartwatch_demo/main.dart';

void main() {
  for (final size in <Size>[const Size(192, 192), const Size(198, 242)]) {
    testWidgets('counter fits and responds on a ${size.width}x${size.height} display', (
      WidgetTester tester,
    ) async {
      tester.view.devicePixelRatio = 1;
      tester.view.physicalSize = size;
      addTearDown(tester.view.resetDevicePixelRatio);
      addTearDown(tester.view.resetPhysicalSize);

      await tester.pumpWidget(const SmartwatchDemo());
      expect(find.text('0'), findsOneWidget);
      await tester.tap(find.byKey(const Key('increment')));
      await tester.pump();
      expect(find.text('1'), findsOneWidget);
      expect(tester.takeException(), isNull);
    });
  }
}
