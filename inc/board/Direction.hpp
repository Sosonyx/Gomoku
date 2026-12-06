#pragma once

#include "board/BoardConfig.hpp"
#include "board/Move.hpp"


struct StepDir {
	static constexpr uint8_t	nDirection = 4;
	using ssize_t = BoardConfig::ssize_t;

	enum Direction: uint8_t {
		HORIZONTAL,
		VERTICAL,
		PLUS_DIAG,	// Line equation is: y = x	// Goes left-up to right-down because of screen coordinate system
		MINUS_DIAG	// Line equation is: y = -x	// Goes left-down to right-up because of screen coordinate system
	};

	enum DirectionSign: uint8_t {
		POSITIVE,
		NEGATIVE,
	};

	ssize_t x;
	ssize_t y;

	inline static constexpr StepDir DirectionVectors(const StepDir::Direction dir) {
		switch (dir) {
			case StepDir::HORIZONTAL: return {1, 0};
			case StepDir::VERTICAL:   return {0, 1};
			case StepDir::PLUS_DIAG:  return {1, 1};
			default:                  return {1, -1};
		}
	}
};

constexpr inline StepDir operator-(const StepDir dir) {
	return {static_cast<StepDir::ssize_t>(-dir.x), static_cast<StepDir::ssize_t>(-dir.y)};
}

constexpr inline StepDir operator*(const StepDir dir, const ssize_t n) {
	return {static_cast<StepDir::ssize_t>(n * dir.x), static_cast<StepDir::ssize_t>(n * dir.y)};
}

constexpr inline StepDir operator*(const ssize_t n, const StepDir dir) {
	return {static_cast<StepDir::ssize_t>(n * dir.x), static_cast<StepDir::ssize_t>(n * dir.y)};
}
