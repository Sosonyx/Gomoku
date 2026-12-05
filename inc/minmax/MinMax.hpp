#pragma once

#include <cstdint>
#include <algorithm>

#include "StaticVector.hpp"

#include "core/Enums.hpp"
#include "board/BoardConfig.hpp"
#include "board/Board.hpp"

#include "analysis/ScoringWeights.hpp"

struct MoveScore
{
	using Score = int64_t;	// Maybe use a better struct ? with the game result (tie win loss)
	Move	move;
	Score	score = 0;
	// Store result (win loss tie)

	MoveScore(void) noexcept :	move(Move::InvalidMove) {};
	MoveScore(const Move &move, Score score = Score()) noexcept :	move(move), score(score) {};

	// Add a comparator method for the score and result
	
	// MoveScore &operator -=(const  MoveScore::Score &nextMoveScore)
	// MoveScore &operator +=(const  MoveScore::Score &nextMoveScore)
	
	//	-> Increment our score based on another score

	// Method to get imediate score ?
};

class MinMax
{
	public:
		using ScoreType = MoveScore::Score;
		using DepthType = uint64_t;
		using MoveVector = StaticVector<Move>;
		using MoveScoreVector = StaticVector<MoveScore>;
		

		static constexpr inline	DepthType	MaxDepth = 5u;
		static constexpr inline	DepthType	MaxSearchMoves = 10u;

		static constexpr inline ScoreType	Inf = ScoringWeights::Win;

		enum class Obvious { None, Win, Forced, Lost }; // Forced is when we have to play a move to avoid losing next turn

	private:
		Board 		&_board;

		const PlayerID	_player;
		const PlayerID	_otherPlayer;

		const DepthType _depth;
		const DepthType _maxDepth;

		ScoreType	_alpha = -MinMax::Inf;
		ScoreType	_beta = MinMax::Inf;

		DepthType	_searchedMove = 0;

	private:
		MinMax(void) = delete;

		// Make another, reversing the player and alpha beta
		MinMax(const MinMax &other);
		
		MinMax(Board &board, PlayerID player, DepthType maxDepth = MinMax::MaxDepth);
		~MinMax() = default;

		// void	getOnlyGoodMovesToSearch(Board &board, const PlayerID player, Move moves[Board::NBoardPositions]) const

		MoveScore	evalOneMoveRecursive(const MoveScore moveScore);

		Obvious		removeBadMoves(const MoveVector &allMoves, MoveScoreVector &legalMoves);

		MoveScore	negamax(void);

		DepthType	getSearchedMoves(void) const {
			return (_searchedMove);
		}

	
	public:
		static Move	getBestMove(Board boardCpy, PlayerID player, DepthType maxDepth = MaxDepth);
};
