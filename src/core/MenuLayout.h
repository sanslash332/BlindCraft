// SPDX-License-Identifier: MIT
#pragma once

#include <optional>
#include <string>
#include <string_view>
#include <vector>

namespace bc::MenuLayout {

struct CursorMove { size_t index; bool wrapped; };

// Replay relative moves in order. Report wrapping on the last step, which is
// the one announced when a native transaction deferred several Tab presses.
template <typename Directions, typename Usable>
CursorMove moveCursor(size_t size, size_t at, const Directions& directions, Usable usable) {
  CursorMove result{at, false};
  if (!size) return result;
  for (const int dir : directions) {
    const size_t before = result.index;
    for (size_t tries = 0; tries < size; ++tries) {
      result.index = (result.index + (dir > 0 ? 1 : size - 1)) % size;
      if (usable(result.index)) break;
    }
    result.wrapped = dir > 0 ? result.index <= before : result.index >= before;
  }
  return result;
}

// StarCraft's logical canvas, independent of the window's scaled size.
inline constexpr int kWidth = 640, kHeight = 480;

// Coordinates in logical pixels; right and bottom are exclusive.
struct Rect { int left, top, right, bottom; };
struct Point { int x, y; };

// The expanded Classic combo includes its original, non-selectable field.
Rect comboEntries(Rect expanded, int rowHeight, bool opensUp);
// Pointer position for native drag-scrolling. If the required edge is
// outside the canvas, stop rather than aiming at an unrelated control.
std::optional<Point> comboScrollPoint(Rect expanded, int rowHeight, bool opensUp, bool scrollUp);

// The visible portion of a List or an open Combo popup. All row indices
// refer to the whole set of entries, not just the rows on screen.
struct Rows {
  Rect rect;
  int firstShown, rowHeight, rowsShown, entryCount;
};

// Center a click on an existing, visible row. Never substitute the center
// of the control for a missing row: that could select a different map.
std::optional<Point> rowCenter(const Rows& rows, int targetIndex);

// Create and CreateMulti share the same semantic control IDs.
enum class DialogKind { Other, CreateGame };

// Visible static text from the same dialog, in logical coordinates.
struct StaticLabel { Rect rect; std::string_view text; };

// A translation key (optionally with a one-based player number), or a copy
// of the associated native text.
struct ControlLabel {
  std::string_view key;
  int player = 0;
  std::string text;
};

// Find a contextual label for an unnamed control. Known control IDs take
// precedence; otherwise use nearby aligned text to its left or above.
std::optional<ControlLabel> labelFor(DialogKind kind, int index, Rect control,
                                     const std::vector<StaticLabel>& labels);

}  // namespace bc::MenuLayout