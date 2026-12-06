#pragma once

#include <iostream>

#include "board/BoardConfig.hpp"

struct Move
{
	using	size_t = BoardConfig::size_t;
	size_t x = 0;
	size_t y = 0;
	inline constexpr Move(void) noexcept = default;
	inline constexpr Move(const size_t _x,const size_t _y) noexcept:	x(_x), y(_y)  {}

	friend constexpr bool	operator==(const Move &moveA, const Move &moveB) noexcept = default;
	friend constexpr bool	operator!=(const Move &moveA, const Move &moveB) noexcept = default;

	static const Move	InvalidMove;

	friend std::ostream	&operator<<(std::ostream &os, const Move &move);
};

using Position = Move;
