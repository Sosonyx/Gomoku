#pragma once

#include <cstdint>
#include "board/BoardConfig.hpp"

// TO ADAPT WHILE PLAYING

namespace ScoringWeights {
    // Win lose
	using ScoreType = std::int32_t;
    constexpr ScoreType Win = 1'000'000;
    constexpr ScoreType Lose = -Win;

    // Open position score
    constexpr ScoreType Free4 = Win / 2;
    constexpr ScoreType Free3 = 10000;
    constexpr ScoreType Free2 = 1000;
    constexpr ScoreType Free1 = 400;

    // Half blocked position score
    constexpr ScoreType HalfBlocked4 = Win / 4;
    constexpr ScoreType HalfBlocked3 = 1000;
    constexpr ScoreType HalfBlocked2 = 100;
    constexpr ScoreType HalfBlocked1 = 7;

    inline constexpr ScoreType TraitOpen[5]    = {1, 1, 1, 3, 1};	// we multiply by 3 only if its a open 3 and its our turn
    inline constexpr ScoreType TraitHalf[5]    = {1, 1, 1, 1, 3};	// half 4 and its our turn

    // Capture score
    inline constexpr ScoreType CaptureScore[BoardConfig::nCaptureToWin + 1] = {
		0,
		100,
		1000,
		10000,
		ScoringWeights::Win / 4,
		ScoringWeights::Win
	};
}
