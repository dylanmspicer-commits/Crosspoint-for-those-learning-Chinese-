#pragma once

#include <algorithm>
#include <cstdlib>
#include <utility>

#include "components/themes/BaseTheme.h"

namespace selectionGeometry {
// Consume press edges only: display refresh can outlast the input's held-state snapshot.
inline int horizontalIndex(const int selected, const int count, const bool leftPressed, const bool rightPressed,
                           const bool readingOrderRtl = false) {
  if (count <= 0) return -1;
  const int direction = static_cast<int>(rightPressed) - static_cast<int>(leftPressed);
  return std::clamp(selected + (readingOrderRtl ? -direction : direction), 0, count - 1);
}

inline int keepVisible(const int position, const int extent, const int start, const int size) {
  return position < start ? start - position : std::min(0, start + size - position - extent);
}

inline bool atBottomEdge(const Rect safe, const int lineHeight, const int x, const int y) {
  return x >= safe.x && x < safe.x + safe.width && y >= safe.y + safe.height - lineHeight;
}

inline bool nearerWord(const Rect candidate, const Rect current, const int x, const int y) {
  const auto distance = [x, y](const Rect word) {
    return std::pair{std::abs(word.y + word.height / 2 - y), std::max({word.x - x, 0, x - (word.x + word.width)})};
  };
  return distance(candidate) < distance(current);
}

struct Toolbar {
  Rect box{};
  Rect buttons{};
};

// Anchor to the first visible word. A multi-page range may have only one visible handle.
inline Toolbar toolbar(const Rect safe, const Rect selection, Rect start, Rect end, const int width,
                       const int buttonHeight, const int previewHeight, const int gap) {
  const int x = std::clamp(selection.x, safe.x, safe.x + safe.width - width);
  const int bottom = safe.y + safe.height;
  if (!start.height) start = end;
  if (!end.height) end = start;
  if (!start.height) start.y = end.y = safe.y;
  if (start.y > end.y) std::swap(start, end);
  const int above = std::min(selection.y, start.y);
  const int below = std::max(selection.y + selection.height, end.y + end.height);
  const auto place = [&](const int y, const int height) {
    return Toolbar{Rect{x, y, width, height}, Rect{x, y + height - buttonHeight, width, buttonHeight}};
  };

  // A long passage can fill the page. Keep both handles free even if the box has to sit over the passage.
  for (const int height : {buttonHeight + previewHeight, buttonHeight}) {
    if (above - gap - height >= safe.y) return place(above - gap - height, height);
    if (below + gap + height <= bottom) return place(below + gap, height);
    const int middle = start.y + start.height + gap;
    if (middle + height + gap <= end.y) return place(middle, height);
    if (start.y - gap - height >= safe.y) return place(start.y - gap - height, height);
    if (end.y + end.height + gap + height <= bottom) return place(end.y + end.height + gap, height);
  }
  return Toolbar{};
}

inline Rect button(const Rect actions, const int index, const int padding, const int count = 3) {
  const int width = (actions.width - padding * (count + 1)) / count;
  return Rect{actions.x + padding + index * (width + padding), actions.y + padding, width,
              actions.height - padding * 2};
}

inline bool contains(const Rect rect, const int x, const int y) {
  return x >= rect.x && x < rect.x + rect.width && y >= rect.y && y < rect.y + rect.height;
}

inline int actionAt(const Rect actions, const int padding, const int x, const int y, const int count = 3) {
  for (int i = 0; i < count; ++i) {
    if (contains(button(actions, i, padding, count), x, y)) return i;
  }
  return -1;
}
}  // namespace selectionGeometry
