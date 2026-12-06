#pragma once

#include <exception>
#include <iostream>

#include <cstdint>
#include <vector>

#include "render/Render.hpp"

#include "game/Settings.hpp"

#include "board/Board.hpp"
#include "board/RestoreMoveInfo.hpp"
#include "core/Enums.hpp"

class Game {
	private:
		Render	&_render;

		Settings	_settings;
		PlayerType	_players[2] = {PlayerType::HUMAN, PlayerType::HUMAN};

	private:
		Game(Render &render);
		~Game();
		
		void	_routine();

		bool	_menu();
		Stone	_startGame();
		void	_undoLastTurn(Board &board, std::vector<RestoreMoveInfo> &history, PlayerID &turn,
							PlayerID &lastPlayer, double &lastMoveTime);
		void	_renderScore(Stone winner);

	public:
		static uint8_t	playGame();

};
