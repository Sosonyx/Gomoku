#pragma once

#include <ranges>
#include <array>
#include <iostream>

#include "board/BoardConfig.hpp"
#include "analysis/Direction.hpp"

struct Move
{
	using	MovesArray = std::array<Move, BoardConfig::NBoardPositions>;

	using	size_t = BoardConfig::size_t;
	size_t x = 0;
	size_t y = 0;
	inline constexpr Move(void) noexcept = default;
	inline constexpr Move(const size_t _x,const size_t _y) noexcept:	x(_x), y(_y)  {}

	friend constexpr bool	operator==(const Move &moveA, const Move &moveB) noexcept = default;
	friend constexpr bool	operator!=(const Move &moveA, const Move &moveB) noexcept = default;

	inline constexpr Move	&operator+=(const StepDir &stepdDir) {
		x += stepdDir.x;
		y += stepdDir.y;
		return (*this);
	}

	static const Move	InvalidMove;

	static constexpr auto	AllMoves(void) noexcept {
		return (std::views::iota(0, static_cast<int>(BoardConfig::NBoardPositions))| std::views::transform([](int i) {
                   return (Move(static_cast<size_t>(i / BoardConfig::BoardSize), static_cast<size_t>(i % BoardConfig::BoardSize)));
				})
		);
	}

	friend std::ostream	&operator<<(std::ostream &os, const Move &move);
};

using Position = Move;

inline constexpr Position	operator+(const Position &pos, const StepDir &stepdDir) {
	return (Position(static_cast<Move::size_t>(static_cast<int>(pos.x) + static_cast<int>(stepdDir.x)),
		static_cast<Move::size_t>(static_cast<int>(pos.y) + static_cast<int>(stepdDir.y))));
}

