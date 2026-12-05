#include <iostream>
#include <chrono>

#include "game/Game.hpp"
#include "core/Enums.hpp"

#include "minmax/MinMax.hpp"
#include "MinMax.hpp"

// #define TEST

#ifdef TEST

Stone	startGame(void) {
	Settings	settings;
	Board		board(settings);
	PlayerID	turn = PlayerID::P1;
	double		lastMoveTime = 0.0;

	while (!board.done()) {
		Move move;

		const auto moveStart = std::chrono::steady_clock::now();

		if (turn == PlayerID::P2)	move = MinMax::getBestMove(board, turn);
		else						move = getBestMove(board, turn);

		if (move == Move::InvalidMove) {
			//handle invalid move if there is ones
			continue; // temporary, just to test the loop
		}
		board.playStone(move, turn);

		const auto moveEnd = std::chrono::steady_clock::now();
		lastMoveTime = std::chrono::duration<double>(moveEnd - moveStart).count();
		std::cout << std::format("{} {:10}", turn == PlayerID::P1 ? "P1" : "P2", lastMoveTime) << std::endl;

		if (turn == PlayerID::P1)	turn = PlayerID::P2;
		else						turn = PlayerID::P1;
	}
	
	return (board.getWinner());
}

int	main(void)
{
	Stone winner = startGame();

	if (winner == Stone::NONE) 		std::cout << "Tie";
	else if (winner == Stone::P1)	std::cout << "P1";
	else if (winner == Stone::P2)	std::cout << "P2";
	std::cout << std::endl;
}

#else


int	main(void)
{


	return (Game::playGame());
}
#endif
