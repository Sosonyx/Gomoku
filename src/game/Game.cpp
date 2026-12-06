#include "game/Game.hpp"
#include "analysis/LineView.hpp"
#include "MinMax.hpp"

#include "board/RestoreMoveInfo.hpp"

#include <chrono>
#include <functional>
#include <vector>

Stone	Game::_startGame() {
	Board		board(_settings);
	PlayerID	turn = PlayerID::P1;
	PlayerID	lastPlayer = PlayerID::P1;
	double	lastMoveTime = 0.0;
	std::vector<RestoreMoveInfo>	history;

	while (!board.done()) {
		SDL_Event	event;

		while (SDL_PollEvent(&event)) {
			if (event.type == SDL_QUIT || (event.type == SDL_KEYDOWN && event.key.keysym.sym == SDLK_ESCAPE))
				exit(0);
		}
		_render.renderGame(board, lastPlayer, lastMoveTime, board.getCapture(PlayerID::P1), board.getCapture(PlayerID::P2));

		Move move;
		const auto moveStart = std::chrono::steady_clock::now();

		if (_players[toInt(turn)] == PlayerType::AI) {
			move = getBestMove(board, turn, static_cast<uint64_t>(_settings.aiDifficulty)); // AI move generation
		} else {
			bool	undo = false;
			const std::function<Move(void)>	suggest = [&]() {
				return (getBestMove(board, turn, static_cast<uint64_t>(_settings.aiDifficulty)));
			};

			move = _render.detectPlayerMove(board, turn, lastPlayer, lastMoveTime, // Human move detection
				board.getCapture(PlayerID::P1), board.getCapture(PlayerID::P2), suggest, undo);
			if (undo) {
				_undoLastTurn(board, history, turn, lastPlayer, lastMoveTime);
				continue;
			}
		}
		if (move == Move::InvalidMove) {
			continue;
		}
		history.push_back(board.RMI_playStone(move, turn)); // Play the move on the board

		const auto moveEnd = std::chrono::steady_clock::now();
		lastMoveTime = std::chrono::duration<double>(moveEnd - moveStart).count();
		lastPlayer = turn;
		if (history.back().captured())
			_render.renderCaptureAnimation(board, history.back(), lastMoveTime);

		if (turn == PlayerID::P1)	turn = PlayerID::P2;
		else						turn = PlayerID::P1;
	}
	const Stone winner = board.getWinner();
	_render.renderVictory(board, winner, lastPlayer, lastMoveTime);
	return (winner);
}

void	Game::_undoLastTurn(Board &board, std::vector<RestoreMoveInfo> &history, PlayerID &turn,
							PlayerID &lastPlayer, double &lastMoveTime) {
	bool	humanMoved = false;

	for (const RestoreMoveInfo &info : history)
		humanMoved = humanMoved || _players[toInt(info._player)] == PlayerType::HUMAN;
	if (!humanMoved)
		return ;

	while (!history.empty()) {
		turn = history.back()._player;
		board.RestoreMove(history.back());
		history.pop_back();
		if (_players[toInt(turn)] == PlayerType::HUMAN)
			break ;
	}
	lastPlayer = getOther(turn);
	lastMoveTime = 0.0;
}

// True on exit
bool	Game::_menu() {
	SDL_Event	event;

	while (true) {
		_render.renderMenu(_players[0], _players[1], _settings.aiDifficulty,
			_settings.capture2, _settings.free3);
		while (SDL_PollEvent(&event)) {
			if (event.type == SDL_QUIT)
				return (true);
			if (event.type == SDL_MOUSEBUTTONDOWN && event.button.button == SDL_BUTTON_LEFT)
			{
				if (_render.isStartButton(event.button.x, event.button.y))
					return (false);
				else if (_render.isExitButton(event.button.x, event.button.y))
					return (true);
				else if (_render.isPlayerButton(PlayerID::P1, PlayerType::HUMAN, event.button.x, event.button.y))
					_players[0] = PlayerType::HUMAN;
				else if (_render.isPlayerButton(PlayerID::P1, PlayerType::AI, event.button.x, event.button.y))
					_players[0] = PlayerType::AI;
				else if (_render.isPlayerButton(PlayerID::P2, PlayerType::HUMAN, event.button.x, event.button.y))
					_players[1] = PlayerType::HUMAN;
				else if (_render.isPlayerButton(PlayerID::P2, PlayerType::AI, event.button.x, event.button.y))
					_players[1] = PlayerType::AI;
				else if (_render.isCaptureButton(true, event.button.x, event.button.y))
					_settings.capture2 = true;
				else if (_render.isCaptureButton(false, event.button.x, event.button.y))
					_settings.capture2 = false;
				else if (_render.isFreeThreeButton(true, event.button.x, event.button.y))
					_settings.free3 = true;
				else if (_render.isFreeThreeButton(false, event.button.x, event.button.y))
					_settings.free3 = false;
				else if (_render.isDifficultyButton(AIDifficulty::Easy, event.button.x, event.button.y))
					_settings.aiDifficulty = AIDifficulty::Easy;
				else if (_render.isDifficultyButton(AIDifficulty::Medium, event.button.x, event.button.y))
					_settings.aiDifficulty = AIDifficulty::Medium;
				else if (_render.isDifficultyButton(AIDifficulty::Hard, event.button.x, event.button.y))
					_settings.aiDifficulty = AIDifficulty::Hard;
			}
			if (event.type == SDL_KEYDOWN && event.key.keysym.sym == SDLK_ESCAPE)
				return (true);
		}
		SDL_Delay(20); // delay to prevent high CPU usage from polling
	}
}

void	Game::_routine() {
	while (1){
		bool	exitMenu = _menu();
		
		if (exitMenu == true)
			break ;
		
		Stone winner = _startGame();
		_renderScore(winner);
	}
}

void Game::_renderScore(Stone winner) {
	if (winner == Stone::NONE)
		std::cout << "Tie" << std::endl;
	else if (winner == Stone::P1)
		std::cout << "P1" << std::endl;
	else
		std::cout << "P2" << std::endl;
	(void)winner;
}

Game::Game(Render &render)
	: _render(render)
{}

Game::~Game() {}

uint8_t	Game::playGame() {
	try {
		Render	render;
		render.initRender();
		Game	game(render);

		game._routine();
	} catch (const std::exception &e) {
		std::cerr << e.what() <<std::endl;
		return (1);
	}
	return (0);
}
