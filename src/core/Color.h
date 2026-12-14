#pragma once

#include <optional>

namespace fireworks {

/// The eight fireworks colours.  The first four are used by the fixed levels;
/// generated levels progressively use more of the remaining colours.
enum class Color {
    Red,
    Green,
    Blue,
    Yellow,
    Purple,
    Orange,
    Cyan,
    Magenta,
    None
};

constexpr int kPlayableColorCount = 8;

constexpr int kTubeCapacity = 4;

inline bool isPlayableColor(Color color) { return color != Color::None; }

/// Single-letter code used by level definitions and tests.
char colorCode(Color color);

/// Parses the single-letter code used by level definitions.
std::optional<Color> colorFromCode(char code);

/// Stable English name (useful for logs and the save format, if needed).
const char* colorName(Color color);

}  // namespace fireworks
