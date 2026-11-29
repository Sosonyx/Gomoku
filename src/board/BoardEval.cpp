#include <algorithm>

#include "board/Board.hpp"
#include "search/Evaluate.hpp"

namespace {

struct Step { int dx; int dy; };
constexpr Step	Steps[4] = { {1, 0}, {0, 1}, {1, 1}, {1, -1} };

constexpr int	Size = Board::BoardSize;

inline bool	inside(const int x, const int y) {
	return (x >= 0 && x < Size && y >= 0 && y < Size);
}

int	freeSpace(const Board::BoardArr<Stone> &grid, int x, int y, const Step s, const int limit) {
	int	n = 0;

	while (n < limit && inside(x, y) && grid[x][y] == Stone::NONE) {
		++n;
		x += s.dx;
		y += s.dy;
	}
	return (n);
}

Score	groupScore(const int len, const int openEnds) {
	const bool	open = (openEnds == 2);

	switch (len) {
		case 1:		return (open ? Free1 : HalfBlocked1);
		case 2:		return (open ? Free2 : HalfBlocked2);
		case 3:		return (open ? Free3 : HalfBlocked3);
		case 4:		return (open ? Free4 : HalfBlocked4);
		default:	return (Win);	// 5 ou plus
	}
}

Score	alignmentsScore(const Board::BoardArr<Stone> &grid, const Stone me) {
	Score	total = 0;

	for (int x = 0; x < Size; ++x) {
		for (int y = 0; y < Size; ++y) {
			if (grid[x][y] != me)
				continue ;
			for (const Step &s : Steps) {
				const int	px = x - s.dx;
				const int	py = y - s.dy;

				if (inside(px, py) && grid[px][py] == me)
					continue ;

				int	len = 1;
				while (inside(x + len * s.dx, y + len * s.dy) && grid[x + len * s.dx][y + len * s.dy] == me)
					++len;
				if (len >= 5) {
					total += Win;
					continue ;
				}

				const int	need = 5 - len;
				const int	before = freeSpace(grid, px, py, Step{-s.dx, -s.dy}, need);
				const int	after = freeSpace(grid, x + len * s.dx, y + len * s.dy, s, need);

				if (before + after < need)
					continue ;
				total += groupScore(len, (before > 0) + (after > 0));
			}
		}
	}
	return (total);
}

}	// namespace

Score	Board::evaluate(const PlayerID player) const {
	const PlayerID	other = getOther(player);
	const size_t	maxCapture = nCaptureToWin;

	Score	total = alignmentsScore(_board, toStone(player)) - alignmentsScore(_board, toStone(other));

	total += CaptureScore[std::min<size_t>(_nCapture[toInt(player)], maxCapture)];
	total -= CaptureScore[std::min<size_t>(_nCapture[toInt(other)], maxCapture)];
	return (std::clamp(total, -MaxEval, MaxEval));
}