#include "MinMax.hpp"
#include "board/RestoreMoveInfo.hpp"
#include "analysis/ScoringWeights.hpp"

#include <algorithm>
#include <chrono>
#include <cstring>

namespace {
	struct MoveScore
{
	using Score = int64_t;	// Maybe use a better struct ? with the game result (tie win loss)
	Move	move;
	Score	score = 0;
	// Store result (win loss tie)

	MoveScore(void) noexcept :	move(Move::InvalidMove) {};
	MoveScore(const Move &move) noexcept :	move(move) {};

	// Add a comparator method for the score and result
	
	// MoveScore &operator -=(const  MoveScore::Score &nextMoveScore)
	// MoveScore &operator +=(const  MoveScore::Score &nextMoveScore)
	
	//	-> Increment our score based on another score

	// Method to get imediate score ?
};

namespace MinMax {
	constexpr uint64_t			MaxDepth = 5;
	constexpr int 				MaxSearchMoves[] = {10, 8, 6, 5, 4, 3};

	constexpr MoveScore::Score	Inf = ScoringWeights::Win;

	// Garde-fou en temps : au dela de TimeLimit la recherche en cours est abandonnee
	constexpr std::chrono::milliseconds	TimeLimit{450};
	constexpr uint64_t					CheckEvery = 16;  	// on ne lit l'horloge que tous les CheckEvery noeuds
};

using Clock = std::chrono::steady_clock;

struct SearchClock {
	Clock::time_point	deadline;
	uint64_t			nodes = 0;
	bool				abortable = false;	// faux pour la profondeur 1 : on veut toujours un coup
	bool				timeUp = false;
};
SearchClock	g_clock;
uint64_t	g_lastDepth = 0;

	enum class Obvious { None, Win, Forced, Lost }; // Forced is when we have to play a move to avoid losing next turn

Obvious	checkObvious(Board &board, const PlayerID player, Move moves[], int &nMoves, Move &winMove)
{
	const PlayerID	other = getOther(player);

	// 1 un de mes coups gagne t il tout de suite ?
	for (int i = 0; i < nMoves; ++i) {
		const RestoreMoveInfo	rmi = board.RMI_playStone(moves[i], player);
		const bool				wins = board.done() && board.getWinner() == toStone(player);

		board.RestoreMove(rmi);
		if (wins) {
			winMove = moves[i];
			return (Obvious::Win);
		}
	}

	Move		oppMoves[Board::NBoardPositions];
	Move		threats[Board::NBoardPositions];
	int			nThreats = 0;
	const int	nOpp = board.generateMoves(other, oppMoves);

	for (int i = 0; i < nOpp; ++i) {
		const RestoreMoveInfo	rmi = board.RMI_playStone(oppMoves[i], other);
		const bool				oppWins = board.done() && board.getWinner() == toStone(other);

		board.RestoreMove(rmi);
		if (oppWins)
			threats[nThreats++] = oppMoves[i];
	}
	if (nThreats == 0)
		return (Obvious::None);

	int	nKept = 0;
	for (int i = 0; i < nMoves; ++i) {
		const RestoreMoveInfo	rmi = board.RMI_playStone(moves[i], player);
		bool					safe = true;

		for (int t = 0; t < nThreats && safe; ++t) {
			if (board.getStoneAt(threats[t]) != Stone::NONE || !board.isMoveLegal(threats[t], other))
				continue ;
			const RestoreMoveInfo	rmiOpp = board.RMI_playStone(threats[t], other);

			safe = !(board.done() && board.getWinner() == toStone(other));
			board.RestoreMove(rmiOpp);
		}
		board.RestoreMove(rmi);
		if (safe)
			moves[nKept++] = moves[i];
	}
	nMoves = nKept;
	return (nKept == 0 ? Obvious::Lost : Obvious::Forced);
}

void	getOnlyGoodMovesToSearch(Board &board, const PlayerID player, Move moves[Board::NBoardPositions], int &nMoves, int keepMax) // We ran the moves and keep only the best ones, to reduce the search space
{
	MoveScore	ranked[Board::NBoardPositions];

	for (int i = 0; i < nMoves; ++i) {
		const RestoreMoveInfo	rmi = board.RMI_playStone(moves[i], player);

		ranked[i].move = moves[i];

		if (!board.done())								ranked[i].score = -board.evaluate(getOther(player));	// apres mon coup, le trait est a l'adversaire
		else if (board.getWinner() == toStone(player))	ranked[i].score = MinMax::Inf;
		else if (board.getWinner() == Stone::NONE)		ranked[i].score = 0;
		else											ranked[i].score = -MinMax::Inf;

		board.RestoreMove(rmi);
	}

	const int	keep = std::min(nMoves, keepMax);	
	std::partial_sort(ranked, ranked + keep, ranked + nMoves, [](const MoveScore &left, const MoveScore &right) { // Sort by score descending
			return (left.score > right.score);
	});

	// Only take the not losing moves
	nMoves = std::count_if(ranked, ranked + keep, [](const MoveScore &ref) -> bool { return (ref.score >= 0); });
	if (!nMoves)
		nMoves = keep;

	for (int i = 0; i < nMoves; ++i)
		moves[i] = ranked[i].move;
}

MoveScore	negamax(Board &board, const PlayerID player, const uint64_t depth, const uint64_t maxDepth, const uint64_t movesSinceBeginning,
					MoveScore::Score alpha, const MoveScore::Score beta)
{
	MoveScore	best;

	if (g_clock.timeUp)
		return (best);
	if (g_clock.abortable && ++g_clock.nodes % MinMax::CheckEvery == 0 && Clock::now() >= g_clock.deadline) {
		g_clock.timeUp = true;
		return (best);
	}

	// If we are at the max depth, return the score of the board for the player
	if (depth >= maxDepth) {
		best.score = board.evaluate(player);
		return (best);
	}
	// Generate all legal moves for the player
	Move		moves[Board::NBoardPositions];
	int			nMoves = board.generateMoves(player, moves);

	if (nMoves == 0) {
		return (best);
	}

	if (nMoves == 1) {
		
		best.move = moves[0];
		return best;
	}

	if (depth == 0) { // Only check for obvious win / lose at the first depth; maybe check at maxDepth - 1 too??
		const Move	firstMove = moves[0];
		Move		winMove;

		switch (checkObvious(board, player, moves, nMoves, winMove)) {
			case Obvious::Win:
				best.move = winMove;
				best.score = MinMax::Inf - static_cast<MoveScore::Score>(movesSinceBeginning + 1);
				return (best);
			case Obvious::Lost:
				best.move = firstMove;
				best.score = -(MinMax::Inf - static_cast<MoveScore::Score>(movesSinceBeginning + 2));
				return (best);
			default:
				break ;
		}
	}

	if (depth + 1 < maxDepth)
		getOnlyGoodMovesToSearch(board, player, moves, nMoves, MinMax::MaxSearchMoves[std::min(depth, std::size(MinMax::MaxSearchMoves) - 1)]);

	best.score = -MinMax::Inf;
	for (int i = 0; i < nMoves; ++i) {
		const RestoreMoveInfo	rmi = board.RMI_playStone(moves[i], player); // We play each move and get the RestoreMoveInfo to restore the board later
		MoveScore::Score		score;

		if (board.done()) {
			const Stone				winner = board.getWinner();
			const MoveScore::Score	winScore = ScoringWeights::Win - static_cast<MoveScore::Score>(movesSinceBeginning + 1);

			if (winner == Stone::NONE)				score = 0;
			else if (winner == toStone(player))		score = winScore;
			else									score = -winScore;
		} else if (depth + 1 == maxDepth) {
			score = -board.evaluate(getOther(player));	// apres mon coup, le trait est a l'adversaire
		} else {
			score = -negamax(board, getOther(player), depth + 1, maxDepth, movesSinceBeginning + 1, -beta, -alpha).score; // Recursive call to negamax with the other player, alpha and beta are negated and swapped
		}
		board.RestoreMove(rmi);

		if (g_clock.timeUp)	// resultat partiel : on remonte sans rien garder
			return (best);
		if (score > best.score) {
			best.score = score;
			best.move = moves[i];
		}
		if (score > alpha)
			alpha = score;
		if (alpha >= beta)
			break ;
	}
	return (best);
}

}	// namespace

Move	getBestMove(Board boardCpy, PlayerID player, uint64_t maxDepth) {
	// Approfondissement iteratif : profondeur 1, 2, ... maxDepth. On garde le coup du dernier niveau TERMINE.
	// Un niveau interrompu par le temps est jete (resultat partiel non fiable).
	const uint64_t	movesPlayed = boardCpy.getTurnCount();	// vrai numero de coup : "gagner au coup N" est compte depuis le debut de la partie

	g_clock = SearchClock{};
	g_clock.deadline = Clock::now() + MinMax::TimeLimit;
	g_lastDepth = 0;

	Move	best = Move::InvalidMove;

	for (uint64_t d = 1; d <= maxDepth; ++d) {
		g_clock.abortable = (d > 1);
		const MoveScore	r = negamax(boardCpy, player, 0, d, movesPlayed, -MinMax::Inf, MinMax::Inf);

		if (g_clock.timeUp)
			break ;
		best = r.move;
		g_lastDepth = d;
		if (r.score >= MinMax::Inf - 1000 || r.score <= -(MinMax::Inf - 1000))	// victoire / defaite forcee trouvee : inutile d'aller plus loin
			break ;
	}
	return (best);
}

uint64_t	getLastSearchDepth(void) {
	return (g_lastDepth);
}

// TODO : optimise with a transposition table, to avoid re-evaluating the same board position multiple times.

