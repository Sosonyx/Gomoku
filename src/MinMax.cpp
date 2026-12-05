// #include <vector>
// #include <ranges>

// #include "MinMax.hpp"
// #include "board/RestoreMoveInfo.hpp"

// // Only take good moves
// //
// std::vector<MoveScore>	getAllMoves(const Board &board, PlayerID player) {
// 	std::vector<MoveScore>	allMoves;

// 	if (board.empty())
// 		allMoves.push_back(Position(Board::BoardSize / 2, Board::BoardSize / 2));
// 	else {
// 		for (Move move: Move::ViewAll()) {
// 			if (!board.isMoveLegal(move, player))
// 				continue;
// 			allMoves.push_back(move);
// 			// std::cout << move << std::endl;
// 		}
// 	}
// 	if (allMoves.size() > 5)
// 		allMoves.resize(5);
// 	return (allMoves);
// }

// MoveScore::Score	getImmediateScore(Board &board, const Move move, PlayerID player) {
// 	RestoreMoveInfo	RMI = board.RMI_playStone(move, player);
	
// 	MoveScore::Score score = 0;
	
// 	board.RestoreMove(RMI);
// 	return (score);
// }

// MoveScore	getBestMoveScore(Board &board, PlayerID player, uint64_t depth)
// {
// 	std::vector<MoveScore>	moves(getAllMoves(board, player));	// get all Moves

// 	// Goal is to store imediate (no recursive) win / lose / tie
// 	for (auto &oneMove: moves) {
// 		// std::cout << oneMove.move << std::endl;
// 		oneMove.score = getImmediateScore(board, oneMove.move, player);

// 		// If one of them is a win -> return it
// 		// if (oneMove.isWin())
// 		// 	return (oneMove);
// 	}

// 	// Remove the insta lose
// 	//		Also remove bad scores ?	<- alpha beta prunning ??
// 	//		Keep at least N MoveScore ?
	
// 	if (depth < maxDepth) {
// 		for (auto &oneMove: moves) {
// 			// If is done (tie win lose): continue;
// 			// If move not usefull continue; // <- alpha beta prunning ??
// 			RestoreMoveInfo	RMI = board.RMI_playStone(oneMove.move, player);

// 			// Negate because its the other player score
// 			oneMove.score -= getBestMoveScore(board, getOther(player), depth + 1).score;

// 			board.RestoreMove(RMI);
// 		}
// 	}
// 	// select best using std::algorithm and Score comparator member fnc
// 	return (moves[0]);
// }

// Move	getBestMove(Board boardCpy, PlayerID player) {
// 	return (getBestMoveScore(boardCpy, player, 0).move);
// }


#include "MinMax.hpp"
#include "board/RestoreMoveInfo.hpp"
#include "analysis/ScoringWeights.hpp"

#include <algorithm>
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
	constexpr int				MaxSearchMoves = 10;

	constexpr MoveScore::Score	Inf = ScoringWeights::Win;
};

	enum class Obvious { None, Win, Forced, Lost }; // Forced is when we have to play a move to avoid losing next turn

Obvious	checkObvious(Board &board, const PlayerID player, Move moves[], int &nMoves, Move &winMove)
{
	const PlayerID	other = getOther(player);

	// 1. un de mes coups gagne-t-il tout de suite ?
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

void	getOnlyGoodMovesToSearch(Board &board, const PlayerID player, Move moves[Board::NBoardPositions], int &nMoves) // We ran the moves and keep only the best ones, to reduce the search space
{
	MoveScore	ranked[Board::NBoardPositions];

	for (int i = 0; i < nMoves; ++i) {
		const RestoreMoveInfo	rmi = board.RMI_playStone(moves[i], player);

		ranked[i].move = moves[i];

		if (!board.done())								ranked[i].score = board.evaluate(player);
		else if (board.getWinner() == toStone(player))	ranked[i].score = MinMax::Inf;
		else if (board.getWinner() == Stone::NONE)		ranked[i].score = 0;
		else											ranked[i].score = -MinMax::Inf;

		board.RestoreMove(rmi);
	}

	const int	keep = std::min(nMoves, MinMax::MaxSearchMoves);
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

	// If we are at the max depth, return the score of the board for the player
	if (depth >= maxDepth) {
		best.score = board.evaluate(player);
		return (best);
	}

	// Generate all legal moves for the player
	Move		moves[Board::NBoardPositions];
	int			nMoves = board.generateMoves(player, moves);

	// Tie
	if (nMoves == 0) {
		// best.score = 0;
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

	getOnlyGoodMovesToSearch(board, player, moves, nMoves);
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
		
		} else {
			// Dinamicly change the maxDepth ?
			score = -negamax(board, getOther(player), depth + 1, maxDepth, movesSinceBeginning + 1, -beta, -alpha).score; // Recursive call to negamax with the other player
		}
		board.RestoreMove(rmi);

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

Move	getBestMove(Board boardCpy, PlayerID player) {
	const MoveScore	bestMove = negamax(boardCpy, player, 0, MinMax::MaxDepth, 0, -MinMax::Inf, MinMax::Inf);
	
	return (bestMove.move);
}

// TODO : optimise with a transposition table, to avoid re-evaluating the same board position multiple times.
//...

