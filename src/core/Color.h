#pragma once

#include <optional>

namespace fireworks {

/// The four fireworks colours used by every fixed level.
enum class Color { Red, Green, Blue, Yellow, None };

constexpr int kTubeCapacity = 4;

inline bool isPlayableColor(Color color) { return color != Color::None; }

/// Single-letter code used by level definitions and tests.
char colorCode(Color color);

/// Parses the single-letter code used by level definitions.
std::optional<Color> colorFromCode(char code);

/// Stable English name (useful for logs and the save format, if needed).
const char* colorName(Color color);

}  // namespace fireworks
