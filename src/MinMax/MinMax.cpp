#include "minmax/MinMax.hpp"
#include "board/RestoreMoveInfo.hpp"

#include <utility>

MinMax::MinMax(const MinMax &other)
:	_board(other._board),
	_player(other._otherPlayer), _otherPlayer(other._player),
	_depth(other._depth + 1), _maxDepth(other._maxDepth),
	_alpha(-other._beta), _beta(-other._alpha)
{}

MinMax::MinMax(Board &board, PlayerID player, DepthType maxDepth)
:	_board(board), _player(player), _otherPlayer(getOther(player)),
	_depth(0u), _maxDepth(maxDepth)
{}

// Plays the winning move, removes every losing move
MinMax::Obvious	MinMax::removeBadMoves(const MoveVector &allMoves, MoveScoreVector &legalMoves) {
	legalMoves.empty();
	

	StaticVector<Board>	boards;
	{	// Create the boards
		for (const Move move: allMoves) {
			if (!_board.isMoveLegal(move, _player))
				continue ;
			Board &board = boards.push(_board);
			board.playStone(move, _player);

			// If one board is a win then return
			if (board.done() && board.getWinner() == toStone(_player)) {
				legalMoves.empty();
				legalMoves.push(move);
				return (Obvious::Win);
			}
			legalMoves.push(move);
		}
	}

	// std::cout << "Created boards " << std::format("{} {}", boards.size(), legalMoves.size())<< std::endl;
	if (legalMoves.size() == 1) {
		legalMoves[0].score = boards[0].evaluate(_player);
		return (Obvious::Forced);
	}

	{	// Remove losing play
		// Create threatMoves
		MoveVector	threatMoves;
		for (const Move move: allMoves) {
			if (!_board.isMoveLegal(move, _otherPlayer))
				continue ;
			const RestoreMoveInfo	rmi = _board.RMI_playStone(move, _otherPlayer);
			const bool				oppWins = _board.done() && _board.getWinner() == toStone(_otherPlayer);
			
			if (oppWins)
				threatMoves.push(move);
			_board.RestoreMove(rmi);
		}
		// std::cout << "Created threat " << std::format("{}", threatMoves.size()) << std::endl;

		if (threatMoves.size() != 0) {	// If threaths, remove the losing ones
			for (uint64_t i = 0; i < boards.size();) {
				Board					&board = boards[i];
				bool					safe = true;
		
				for (const Move threat: threatMoves) {
					if (!board.isMoveLegal(threat, _otherPlayer))
						continue ;
					const RestoreMoveInfo	rmi = board.RMI_playStone(threat, _otherPlayer);
		
					if (board.done() && board.getWinner() == toStone(_otherPlayer)) {
						safe = false;
						break ;
					}
					board.RestoreMove(rmi);
				}
				if (!safe) {
					boards.remove(i);
					legalMoves.remove(i);
				} else {
					legalMoves[i].score = boards[i].evaluate(_player);
					++i;
				}
			}
			if (legalMoves.size() == 0)
				return (Obvious::Lost); // RETURN A VALUE
		}
	}


	// Evaluate basic score
	for (uint64_t i = 0; i < boards.size(); ++i) {
		const Board &board = boards[i];

		if (!board.done())								legalMoves[i].score = board.evaluate(_player);
		else if (board.getWinner() == toStone(_player))	legalMoves[i].score = MinMax::Inf; // Already done ?
		else if (board.getWinner() == Stone::NONE)		legalMoves[i].score = 0;
		else											legalMoves[i].score = -MinMax::Inf;	// already Done ?
	}
	// std::cout << "After basic score " << std::format("{}", legalMoves.size()) << std::endl;

	// const uint64_t	nPositiveScore = std::count_if(legalMoves.begin(), legalMoves.end(), [](const MoveScore &ref) -> bool { return (ref.score >= 0); });
	const uint64_t	nPositiveScore = MinMax::MaxSearchMoves;
	
	const uint64_t	keep = std::min((nPositiveScore == 0) ? legalMoves.size() : nPositiveScore, MinMax::MaxSearchMoves);

	std::partial_sort(legalMoves.begin(), legalMoves.begin() + keep, legalMoves.end(), [](const MoveScore &left, const MoveScore &right) { // Sort by score descending
			return (left.score > right.score);
	});
	legalMoves.resize(keep);
	// std::cout << std::format("Looking in {}", keep) << std::endl;
	// for (auto moveScore: legalMoves) {
	// 	std::cout << std::format(" - [{}, {}] - {}", moveScore.move.x, moveScore.move.y, moveScore.score) << std::endl;
	// }
	// while (1);
	return (Obvious::None);
}

MoveScore MinMax::negamax(void) {
	MoveScore	bestScore; 
	// If we are at the max depth, return the score of the board for the player
	// if (depth >= maxDepth) {
	// 	best.score = board.evaluate(player);
	// 	return (best);
	// }

	MoveScoreVector	legalMoves;
	{	// Get all legalMoves and their score

		MoveVector		allMoves; // Add all moves, then sort the non illegal ones for player
		_board.generateAllMoves(allMoves);

		// std::cout << "Before depth0Score" << std::endl;
		
		const Obvious	depth0Score = removeBadMoves(allMoves, legalMoves);
		// std::cout << "After depth0Score" << std::endl;

		if (depth0Score == Obvious::Win) {
			legalMoves[0].score = MinMax::Inf - static_cast<ScoreType>(_depth) - 1;
			return (legalMoves[0]);
		}
		else if (depth0Score == Obvious::Lost) {
			legalMoves[0].score = -(MinMax::Inf - static_cast<ScoreType>(_depth) - 2);
			return (legalMoves[0]);
		}
		else if (legalMoves.size() == 0) {
			return (MoveScore());
		}
		else if (legalMoves.size() == 1) {
			return (legalMoves[0]);
		}
	}

	_searchedMove += legalMoves.size();

	bestScore = evalOneMoveRecursive(legalMoves[0]);
	if (bestScore.score > _alpha)
		_alpha = bestScore.score;
	if (_alpha < _beta) {
		for (uint64_t i = 1; i < legalMoves.size(); ++i) {
			legalMoves[i] = evalOneMoveRecursive(legalMoves[i]);
			if (legalMoves[i].score > bestScore.score) {
				bestScore = legalMoves[i];
			}
			if (legalMoves[i].score > _alpha)
				_alpha = legalMoves[i].score;
			if (_alpha >= _beta)
				break ;
		}
	}
	return (bestScore);
}


MoveScore	MinMax::evalOneMoveRecursive(MoveScore moveScore) {
	const RestoreMoveInfo	rmi = _board.RMI_playStone(moveScore.move, _player); // We play each move and get the RestoreMoveInfo to restore the board later


	if (_board.done()) {	// Already done no ?
		const Stone				winner = _board.getWinner();
		const MoveScore::Score	winScore = ScoringWeights::Win - static_cast<MoveScore::Score>(_depth) - 1;
	
		if (winner == Stone::NONE)				moveScore.score = 0;
		else if (winner == toStone(_player))	moveScore.score = winScore;
		else									moveScore.score = -winScore;
	
	} else if (_depth < _maxDepth) {
		// Dinamicly change the maxDepth ?
		MinMax	recOpponent(*this);

		// score = recOpponent.negamax().score;
		moveScore.score = - recOpponent.negamax().score;

		_searchedMove += recOpponent.getSearchedMoves();
	} else
		moveScore.score = _board.evaluate(_player);

	_board.RestoreMove(rmi);
	return (moveScore);
}


Move	MinMax::getBestMove(Board boardCpy, PlayerID player, DepthType maxDepth) {
	MinMax	depth0(boardCpy, player, maxDepth);

	const MoveScore	bestMove = depth0.negamax();
	// std::cout << std::format("Searched {} moves", depth0._searchedMove) << std::endl;
	
	return (bestMove.move);
}
