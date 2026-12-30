/*
 * SPDX-FileCopyrightText: 2026 Capitano contributors
 *
 * SPDX-License-Identifier: MIT
 */
#pragma once

// The pages of the apps name three buttons, and the StopWatch has two: this page shows where the others are. It comes
// once, at the first start, and when it is asked for in Settings.
namespace touch_guide {

// At the start. Nothing when it was already seen.
void showOnce();
void show();
// To be called in every cycle. True while it covers the apps.
bool update();

}  // namespace touch_guide
