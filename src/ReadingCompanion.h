#pragma once
#ifdef CROSSPOINT_CICHUANG
#include <cstdint>
#include <string_view>

namespace readingCompanion {
void begin();
bool enabled();
void tick(bool allowed, void (*boost)());
bool active();
bool pause();
inline constexpr char HIGHLIGHT[] = "+";
bool stop();
bool record(uint32_t book, std::string_view title, uint16_t spine, uint16_t page, std::string_view word,
            std::string_view sentence, unsigned chars = 0, unsigned seconds = 0);
}  // namespace readingCompanion
#endif
