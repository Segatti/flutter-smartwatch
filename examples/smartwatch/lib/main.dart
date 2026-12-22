// Copyright 2014 The Flutter Authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

import 'package:flutter/widgets.dart';

void main() => runApp(const SmartwatchDemo());

class SmartwatchDemo extends StatelessWidget {
  const SmartwatchDemo({super.key});

  @override
  Widget build(BuildContext context) {
    return WidgetsApp(
      color: const Color(0xFF161B22),
      debugShowCheckedModeBanner: false,
      builder: (BuildContext context, Widget? child) => const _CounterScreen(),
    );
  }
}

class _CounterScreen extends StatefulWidget {
  const _CounterScreen();

  @override
  State<_CounterScreen> createState() => _CounterScreenState();
}

class _CounterScreenState extends State<_CounterScreen> {
  int _count = 0;

  @override
  Widget build(BuildContext context) {
    return ColoredBox(
      color: const Color(0xFF161B22),
      child: SafeArea(
        child: LayoutBuilder(
          builder: (BuildContext context, BoxConstraints constraints) {
            return Padding(
              padding: EdgeInsets.symmetric(horizontal: constraints.maxWidth * 0.15),
              child: DefaultTextStyle(
                style: const TextStyle(color: Color(0xFFFFFFFF), fontSize: 16),
                textAlign: TextAlign.center,
                child: Column(
                  mainAxisAlignment: MainAxisAlignment.center,
                  children: <Widget>[
                    const Text('Counter'),
                    Text('$_count', style: const TextStyle(fontSize: 28)),
                    const SizedBox(height: 6),
                    Semantics(
                      button: true,
                      label: 'Increment counter',
                      child: GestureDetector(
                        key: const Key('increment'),
                        behavior: HitTestBehavior.opaque,
                        onTap: () => setState(() => _count += 1),
                        child: const SizedBox(
                          width: 56,
                          height: 56,
                          child: DecoratedBox(
                            decoration: BoxDecoration(
                              color: Color(0xFF6750A4),
                              shape: BoxShape.circle,
                            ),
                            child: Center(child: Text('+', style: TextStyle(fontSize: 28))),
                          ),
                        ),
                      ),
                    ),
                  ],
                ),
              ),
            );
          },
        ),
      ),
    );
  }
}
