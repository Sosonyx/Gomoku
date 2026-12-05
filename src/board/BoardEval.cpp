#include <algorithm>
#include <cstdint>
#include <cstring>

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

Score	groupScore(const int len, const int openEnds) {
	const bool	open = (openEnds == 2);

	switch (len) {
		case 1:		return (open ? ScoringWeights::Free1 : ScoringWeights::HalfBlocked1);
		case 2:		return (open ? ScoringWeights::Free2 : ScoringWeights::HalfBlocked2);
		case 3:		return (open ? ScoringWeights::Free3 : ScoringWeights::HalfBlocked3);
		case 4:		return (open ? ScoringWeights::Free4 : ScoringWeights::HalfBlocked4);
		default:	return (ScoringWeights::Win);	// 5 ou plus
	}
}

// Poids du groupe de `me` qui COMMENCE en (x, y) dans le sens `s` (0 si (x, y) n'est pas la premiere pierre du groupe).
Score	groupAt(const Board::BoardArr<Stone> &grid, const int x, const int y, const Step s, const Stone me) {
	const int	px = x - s.dx;
	const int	py = y - s.dy;

	if (inside(px, py) && grid[px][py] == me)
		return (0);

	int	len = 1;
	while (inside(x + len * s.dx, y + len * s.dy) && grid[x + len * s.dx][y + len * s.dy] == me)
		++len;
	if (len >= 5)
		return (ScoringWeights::Win);

	const int	need = 5 - len;
	const int	before = freeSpace(grid, px, py, Step{-s.dx, -s.dy}, need);
	const int	after = freeSpace(grid, x + len * s.dx, y + len * s.dy, s, need);

	if (before + after < need)
		return (0);
	return (groupScore(len, (before > 0) + (after > 0)));
}

// Somme des poids de tous les groupes de `me` sur la ligne (direction `dir`) qui passe par (x, y).
Score	lineScoreOf(const Board::BoardArr<Stone> &grid, const Stone me, const int dir, int x, int y) {
	const Step	s = Steps[dir];
	Score		total = 0;

	while (inside(x - s.dx, y - s.dy)) {	// retour au debut de la ligne
		x -= s.dx;
		y -= s.dy;
	}
	for (; inside(x, y); x += s.dx, y += s.dy)
		if (grid[x][y] == me)
			total += groupAt(grid, x, y, s, me);
	return (total);
}

// Indice de la ligne de direction `dir` qui passe par (x, y) : ligne, colonne, diagonale, anti-diagonale.
int	lineIndex(const int dir, const int x, const int y) {
	switch (dir) {
		case 0:		return (y);
		case 1:		return (x);
		case 2:		return (x - y + Size - 1);
		default:	return (x + y);
	}
}

}	// namespace

// Une case ne change que les groupes des 4 lignes qui la traversent, pour les deux joueurs
// (une pierre peut en bloquer une autre) : on recalcule ces lignes et on ajuste les totaux.
void	Board::_updateScore(const Position pos) {
	for (int dir = 0; dir < 4; ++dir) {
		const int	id = lineIndex(dir, pos.x, pos.y);

		for (int player = 0; player < 2; ++player) {
			const Score	now = lineScoreOf(_board, static_cast<Stone>(player), dir, pos.x, pos.y);

			_score[player] += now - _lineScore[player][dir][id];
			_lineScore[player][dir][id] = static_cast<std::int32_t>(now);
		}
	}
}

// Score is ALIGNMENTS_SCORE + CAPTURE_SCORE - ALIGNMENTS_SCORE_OTHER - CAPTURE_SCORE_OTHER
// Evaluation du point de vue de `player` : une simple lecture des totaux maintenus par _updateScore.
std::int64_t	Board::evaluate(const PlayerID player) const {
	const int		me = toInt(player);
	const int		other = 1 - me;
	const size_t	maxCapture = nCaptureToWin;

	Score	total = _score[me] - _score[other];

	total += ScoringWeights::CaptureScore[std::min<size_t>(_nCapture[me], maxCapture)];
	total -= ScoringWeights::CaptureScore[std::min<size_t>(_nCapture[other], maxCapture)];
	return (std::clamp(total, -MaxEval, MaxEval));
}
