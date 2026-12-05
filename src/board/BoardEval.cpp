#include <algorithm>
#include <cstdint>

#include "board/Board.hpp"
#include "analysis/ScoringWeights.hpp"

namespace {

using Score = std::int64_t;
constexpr Score MaxEval = ScoringWeights::Win;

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

Score	groupScore(const int len, const int openEnds, const bool hasMove) {
	const bool	open = (openEnds == 2);
	Score		base;

	switch (len) {
		case 1:		base = (open ? ScoringWeights::Free1 : ScoringWeights::HalfBlocked1); break ;
		case 2:		base = (open ? ScoringWeights::Free2 : ScoringWeights::HalfBlocked2); break ;
		case 3:		base = (open ? ScoringWeights::Free3 : ScoringWeights::HalfBlocked3); break ;
		case 4:		base = (open ? ScoringWeights::Free4 : ScoringWeights::HalfBlocked4); break ;
		default:	return (ScoringWeights::Win);	// 5 ou plus
	}
	if (!hasMove)
		return (base);
	return (base * (open ? ScoringWeights::TraitOpen[len] : ScoringWeights::TraitHalf[len]));	// bonus du trait
}

Score	alignmentsScore(const Board::BoardArr<Stone> &grid, const Stone me, const bool hasMove) {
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
					total += ScoringWeights::Win;
					continue ;
				}

				const int	need = 5 - len;
				const int	before = freeSpace(grid, px, py, Step{-s.dx, -s.dy}, need);
				const int	after = freeSpace(grid, x + len * s.dx, y + len * s.dy, s, need);

				if (before + after < need)
					continue ;
				total += groupScore(len, (before > 0) + (after > 0), hasMove);
			}
		}
	}
	return (total);
}

}	// namespace
// Score is ALIGNMENTS_SCORE + CAPTURE_SCORE - ALIGNMENTS_SCORE_OTHER - CAPTURE_SCORE_OTHER
// `player` est le joueur QUI A LE TRAIT (c'est a lui de jouer) : ses alignements recoivent le facteur du trait.
// Attention : apres que X vient de jouer, le trait est a l'adversaire -> utiliser -evaluate(getOther(X)).
std::int64_t	Board::evaluate(const PlayerID player) const {
	const PlayerID	other = getOther(player);
	const size_t	maxCapture = nCaptureToWin;

	Score	total = alignmentsScore(_board, toStone(player), true) - alignmentsScore(_board, toStone(other), false);

	total += ScoringWeights::CaptureScore[std::min<size_t>(_nCapture[toInt(player)], maxCapture)];
	total -= ScoringWeights::CaptureScore[std::min<size_t>(_nCapture[toInt(other)], maxCapture)];
	return (std::clamp(total, -MaxEval, MaxEval));
}
