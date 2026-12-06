#include <iostream>
#include <chrono>

#include "game/Game.hpp"
#include "core/Enums.hpp"

#include "minmax/MinMax.hpp"
#include "MinMax.hpp"


#define GREEN "\033[32m"
#define RED "\033[31m"
#define RESET "\033[0m"

// #define TEST
#ifdef TEST

Stone	startGame(void) {
	Settings	settings;
	settings.free3 = true;
	settings.capture2 = true;
	settings.gameMode = GameMode::Normal;
	Board		board(settings);
	PlayerID	turn = PlayerID::P1;
	double		lastMoveTime = 0.0;

	while (!board.done()) {
		Move move;

		const auto moveStart = std::chrono::steady_clock::now();

		if (turn == PlayerID::P2)	move = getBestMove(board, turn, 8);
		else						move = getBestMove(board, turn, 8);

		if (move == Move::InvalidMove) {
			//handle invalid move if there is ones
			continue; // temporary, just to test the loop
		}
		board.playStone(move, turn);

		const auto moveEnd = std::chrono::steady_clock::now();
		lastMoveTime = std::chrono::duration<double>(moveEnd - moveStart).count();
		if (lastMoveTime > 0.5) {
			std::cout << RED << lastMoveTime << RESET << std::endl;
		} else {
			std::cout << GREEN << lastMoveTime << RESET << std::endl;
		}
		// std::cout << board << std::endl;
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
