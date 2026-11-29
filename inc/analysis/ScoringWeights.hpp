#pragma once

#include <cstdint>

// TO ADAPT WHILE PLAYING

namespace ScoringWeights {
    // Win lose
    constexpr std::int32_t Win = 1000000;
    constexpr std::int32_t Lose = -Win;

    // Open position score
    constexpr std::int32_t Free4 = Win / 2;
    constexpr std::int32_t Free3 = 10000;
    constexpr std::int32_t Free2 = 1000;
    constexpr std::int32_t Free1 = 100;

    // Blocked position score
    constexpr std::int32_t Blocked4 = 0;
    constexpr std::int32_t Blocked3 = 1000;
    constexpr std::int32_t Blocked2 = 100;
    constexpr std::int32_t Blocked1 = 10;

    // Half blocked position score
    constexpr std::int32_t HalfBlocked4 = 10000;
    constexpr std::int32_t HalfBlocked3 = 1000;
    constexpr std::int32_t HalfBlocked2 = 100;
    constexpr std::int32_t HalfBlocked1 = 10;

    // Capture score
    inline constexpr std::int32_t CaptureScore[6] = {0, 100, 1000, 10000, Win / 4, Win};
}