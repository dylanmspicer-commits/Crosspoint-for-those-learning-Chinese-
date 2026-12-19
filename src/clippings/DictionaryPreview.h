#pragma once

#include <cstddef>
#include <string>
#include <string_view>

#include "util/VocabText.h"

namespace dictionaryPreview {
inline constexpr size_t MAX_BYTES = 256;
inline constexpr int MAX_LINES = 3;

// Some dictionaries put "word UK US [pronunciation] [inflections]" before the first sense.
// Leave other bracketed text alone, including pinyin and usage labels.
inline std::string_view skipPronunciation(std::string_view line, const std::string_view word) {
  const auto original = line;
  if (line.starts_with(word)) {
    line.remove_prefix(word.size());
    if (!line.starts_with(' ')) return original;
    line.remove_prefix(1);
  }
  constexpr std::string_view labels = "UK US ";
  if (!line.starts_with(labels)) return original;
  line.remove_prefix(labels.size());
  if (!line.starts_with('[')) return original;
  for (int group = 0; group < 2 && line.starts_with('['); ++group) {
    const size_t close = line.find(']');
    if (close == std::string_view::npos) return original;
    line.remove_prefix(close + 1);
    while (line.starts_with(' ')) line.remove_prefix(1);
  }
  return line;
}

inline std::string summary(std::string_view definition, const std::string_view word, const char headingMarker,
                           const char sectionMarker) {
  constexpr std::string_view separator = " · ";
  std::string result;
  result.reserve(MAX_BYTES);
  std::string_view fallback;
  while (!definition.empty()) {
    const size_t end = definition.find('\n');
    auto line = definition.substr(0, end);
    definition.remove_prefix(end == std::string_view::npos ? definition.size() : end + 1);
    while (line.starts_with(sectionMarker) || line.starts_with(' ') || line.starts_with('\t')) line.remove_prefix(1);
    if (line.empty() || line.front() == headingMarker) continue;
    while (line.ends_with(' ') || line.ends_with('\t') || line.ends_with('\r')) line.remove_suffix(1);
    if (line.empty() || line == word) continue;
    if (result.empty()) {
      if (fallback.empty()) fallback = line;
      line = skipPronunciation(line, word);
      if (line.empty()) continue;
    }
    if (!result.empty()) result += separator;
    const size_t remaining = MAX_BYTES - result.size();
    result += vocabText::sanitize(line, remaining);
    if (line.size() > remaining || (result.size() + separator.size() >= MAX_BYTES && !definition.empty())) {
      vocabText::truncateUtf8(result, MAX_BYTES - 3);
      result += "…";
      break;
    }
  }
  if (result.empty()) return vocabText::sanitize(fallback, MAX_BYTES);
  return result;
}
}  // namespace dictionaryPreview
