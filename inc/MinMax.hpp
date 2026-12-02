#pragma once

// Gaby min max -- subject to change

#include "board/Move.hpp"
#include "board/Board.hpp"
#include "core/Enums.hpp"
#include "analysis/ScoringWeights.hpp"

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

Move	getBestMove(Board boardCpy, PlayerID player);

