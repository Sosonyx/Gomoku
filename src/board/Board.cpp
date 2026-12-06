#include "board/Board.hpp"
#include "game/Game.hpp"
#include "board/RestoreMoveInfo.hpp"

#include <cstring>
#include <cassert>
#include <stdexcept>

Board::Board(void)
:	_lastMoveWinner(Stone::NONE),
	_lastMoveWinningPos(Position(0, 0)),
	_settings(Settings())
{
	std::memset(_board, static_cast<uint8_t>(Stone::NONE), sizeof(_board));
	std::memset(_near, 0, sizeof(_near));
}

Board::Board(const Settings &settings)
:	_lastMoveWinner(Stone::NONE),
	_lastMoveWinningPos(Position(0, 0)),
	_settings(settings)
{
	std::memset(_board, static_cast<uint8_t>(Stone::NONE), sizeof(_board));
	std::memset(_near, 0, sizeof(_near));
}

Stone	Board::_positionHas5(const Position pos) const {
	if (getStoneAt(pos) == Stone::NONE)
		return (Stone::NONE);

	
	if (_bView_Horizontal.isWin(pos) || _bView_Vertical.isWin(pos)
			|| _bView_MinusDiag.isWin(pos) || _bView_PlusDiag.isWin(pos))
		return (getStoneAt(pos));
	return (Stone::NONE);
}

// Check if we took the 5 aligned from previous play
bool	Board::_checkLastMoveWin(void) {
	if (_lastMoveWinner != Stone::NONE) {	// If last turn was winning for the other
		Stone checkAgain = _positionHas5(_lastMoveWinningPos);
		if (_lastMoveWinner == checkAgain) {	// Check again the winner position
			_winningPos = _lastMoveWinningPos;
			return (_setWinner(_lastMoveWinner));
		}
		_lastMoveWinner = Stone::NONE;
	}
	return (false);
}

bool	Board::_checkWinBy5(const Position pos, const PlayerID player) {
	bool	winCanBeCaptured = false;

	// Returns true if the win is safe (cannot be captured) in this view
	auto safeWin = [&](const auto &view) -> bool {
		if (!view.isWin(pos))
			return (false);
		for (const Position stone : view.getBreakableStonesWin(pos))
			if (_settings.capture2 && _canBeCaptured(stone)) {
				winCanBeCaptured = true;	// Check next turn
				return (false);
			}
		return (true);
	};

	if (safeWin(_bView_Horizontal) || safeWin(_bView_Vertical)
		|| safeWin(_bView_PlusDiag) || safeWin(_bView_MinusDiag)) {
		_winningPos = pos;
		return (_setWinner(player));
	}

	if (winCanBeCaptured) {
		_lastMoveWinner = toStone(player);
		_lastMoveWinningPos = pos;
	}
	return (false);
}

bool	Board::_checkWinByCapture(void) {
	if (_nCapture[toInt(PlayerID::P1)] >= nCaptureToWin)	return (_setWinner(PlayerID::P1));
	if (_nCapture[toInt(PlayerID::P2)] >= nCaptureToWin)	return (_setWinner(PlayerID::P2));
	return (_done);
}


bool	Board::_checkWinner(const Position pos, const PlayerID player) {
	_checkLastMoveWin() || _checkWinBy5(pos, player) || _checkWinByCapture();
	return (_done);
}

bool	Board::_canBeCaptured(const Position pos) const {
	if (!_settings.capture2)
		return (false);
	return (_bView_Horizontal.canBeCaptured(pos) || _bView_Vertical.canBeCaptured(pos)
		|| _bView_PlusDiag.canBeCaptured(pos) || _bView_MinusDiag.canBeCaptured(pos));
}

void	Board::_capture2(const Position pos, const PlayerID player, RestoreMoveInfo *pRMI) {
	if (!_settings.capture2)	return ;
	
	if (_bView_Horizontal.makesCapture2(StepDir::POSITIVE, pos)) {
		constexpr const StepDir	&stepDir = _bView_Horizontal.DirectionVector;
	
		++_nCapture[toInt(player)];
		_placeStoneAt(pos + stepDir, Stone::NONE);			
		_placeStoneAt(pos + stepDir * 2, Stone::NONE);			
		if (pRMI != nullptr)
			pRMI->addCapture(_bView_Horizontal.BVDirection, StepDir::POSITIVE);
	}
	if (_bView_Horizontal.makesCapture2(StepDir::NEGATIVE, pos)) {
		constexpr const StepDir	&stepDir = _bView_Horizontal.DirectionVector;
	
		++_nCapture[toInt(player)];
		_placeStoneAt(pos + -stepDir, Stone::NONE);			
		_placeStoneAt(pos + -stepDir * 2, Stone::NONE);			
		if (pRMI != nullptr)
			pRMI->addCapture(_bView_Horizontal.BVDirection, StepDir::NEGATIVE);
	}

	if (_bView_Vertical.makesCapture2(StepDir::POSITIVE, pos)) {
		constexpr const StepDir	&stepDir = _bView_Vertical.DirectionVector;
	
		++_nCapture[toInt(player)];
		_placeStoneAt(pos + stepDir, Stone::NONE);			
		_placeStoneAt(pos + stepDir * 2, Stone::NONE);			
		if (pRMI != nullptr)
			pRMI->addCapture(_bView_Vertical.BVDirection, StepDir::POSITIVE);
	}
	if (_bView_Vertical.makesCapture2(StepDir::NEGATIVE, pos)) {
		constexpr const StepDir	&stepDir = _bView_Vertical.DirectionVector;
	
		++_nCapture[toInt(player)];
		_placeStoneAt(pos + -stepDir, Stone::NONE);			
		_placeStoneAt(pos + -stepDir * 2, Stone::NONE);			
		if (pRMI != nullptr)
			pRMI->addCapture(_bView_Vertical.BVDirection, StepDir::NEGATIVE);
	}

	if (_bView_MinusDiag.makesCapture2(StepDir::POSITIVE, pos)) {
		constexpr const StepDir	&stepDir = _bView_MinusDiag.DirectionVector;
	
		++_nCapture[toInt(player)];
		_placeStoneAt(pos + stepDir, Stone::NONE);			
		_placeStoneAt(pos + stepDir * 2, Stone::NONE);			
		if (pRMI != nullptr)
			pRMI->addCapture(_bView_MinusDiag.BVDirection, StepDir::POSITIVE);
	}
	if (_bView_MinusDiag.makesCapture2(StepDir::NEGATIVE, pos)) {
		constexpr const StepDir	&stepDir = _bView_MinusDiag.DirectionVector;
	
		++_nCapture[toInt(player)];
		_placeStoneAt(pos + -stepDir, Stone::NONE);			
		_placeStoneAt(pos + -stepDir * 2, Stone::NONE);			
		if (pRMI != nullptr)
			pRMI->addCapture(_bView_MinusDiag.BVDirection, StepDir::NEGATIVE);
	}
	if (_bView_PlusDiag.makesCapture2(StepDir::POSITIVE, pos)) {
		constexpr const StepDir	&stepDir = _bView_PlusDiag.DirectionVector;
	
		++_nCapture[toInt(player)];
		_placeStoneAt(pos + stepDir, Stone::NONE);			
		_placeStoneAt(pos + stepDir * 2, Stone::NONE);			
		if (pRMI != nullptr)
			pRMI->addCapture(_bView_PlusDiag.BVDirection, StepDir::POSITIVE);
	}
	if (_bView_PlusDiag.makesCapture2(StepDir::NEGATIVE, pos)) {
		constexpr const StepDir	&stepDir = _bView_PlusDiag.DirectionVector;
	
		++_nCapture[toInt(player)];
		_placeStoneAt(pos + -stepDir, Stone::NONE);			
		_placeStoneAt(pos + -stepDir * 2, Stone::NONE);			
		if (pRMI != nullptr)
			pRMI->addCapture(_bView_PlusDiag.BVDirection, StepDir::NEGATIVE);
	}
}

bool	Board::_makes2Free3(const Move move, const PlayerID player) const {
	constexpr uint16_t	maxFree3 = 2;
	uint16_t			nFree3 = 0;

	if (_bView_Horizontal.isFree4OrWin(move, player) || _bView_Vertical.isFree4OrWin(move, player)
		|| _bView_MinusDiag.isFree4OrWin(move, player) || _bView_PlusDiag.isFree4OrWin(move, player))
		return (false);

	if (_bView_Horizontal.isFree3(move, player)) {
		++nFree3;
		if (nFree3 >= maxFree3)	return (true);
	}
	if (_bView_Vertical.isFree3(move, player)) {
		++nFree3;
		if (nFree3 >= maxFree3)	return (true);
	}
	if (_bView_MinusDiag.isFree3(move, player)) {
		++nFree3;
		if (nFree3 >= maxFree3)	return (true);
	}
	if (_bView_PlusDiag.isFree3(move, player)) {
		++nFree3;
		if (nFree3 >= maxFree3)	return (true);
	}
	return (false);
}

bool	Board::isMoveLegal(const Move move, const PlayerID player) const {
	if (move.x >= Board::BoardSize || move.y >= Board::BoardSize)
		return (false);
	if (_board[move.x][move.y] != Stone::NONE)
		return (false);
	if (_settings.free3 && _makes2Free3(move, player))
		return (false);
	return (true);
}

bool	Board::hasLegalMove(const PlayerID player)	const {
	for (auto x = 0; x < Board::BoardSize; ++x) {
		for (auto y = 0; y < Board::BoardSize; ++y) {
			if (_board[x][y] != Stone::NONE)
				continue ;
			if (isMoveLegal(Position(x, y), player))
				return (true);
		}
	}
	return (false);
}

void	Board::_playStone(const Move move, const PlayerID player, RestoreMoveInfo *pRMI)
{
	if (!isMoveLegal(move, player))
		throw (std::runtime_error("Stone played on board is not legal"));

	_placeStoneAt(move, toStone(player));

	if (_settings.capture2)
		_capture2(move, player, pRMI);
	_checkWinner(move, player);
	if (!_done && !hasLegalMove(getOther(player)))
		_setWinner(Stone::NONE);
}

void	Board::playStone(const Move move, const PlayerID player)
{
	_playStone(move, player);
}

RestoreMoveInfo	Board::RMI_playStone(const Move move, const PlayerID player)
{
	RestoreMoveInfo	RMI(move, player, _lastMoveWinner, _lastMoveWinningPos);
	_playStone(move, player, &RMI);
	return (RMI);
}
void			Board::RestoreMove(const RestoreMoveInfo RMI)
{
	const Stone	stoneMove = getStoneAt(RMI._move);
	if (stoneMove == Stone::NONE)
		throw (std::runtime_error("Board::RestoreMove called with a nonexisting move"));

	const PlayerID	playerMove = toPlayer(stoneMove);

	_placeStoneAt(RMI._move, Stone::NONE);
	_lastMoveWinner = RMI._lastMoveWinner;
	_lastMoveWinningPos = RMI._lastMoveWinningPos;

	_winner = Stone::NONE;
	_done = false;
	_winningPos = Move::InvalidMove;

	if (RMI.captured())
	{
		const Move		move = RMI._move;
		const Stone		stoneOther = getOther(stoneMove);

		for (auto i = 0; i < StepDir::nDirection; ++i) {
			const StepDir::Direction	dir = static_cast<StepDir::Direction>(i);
			const StepDir	stepDir	= StepDir::DirectionVectors(dir);

			if (RMI.captured(dir, StepDir::DirectionSign::POSITIVE)) {
				_placeStoneAt(move.x + stepDir.x, move.y + stepDir.y, stoneOther);			
				_placeStoneAt(move.x + 2 * stepDir.x, move.y + 2 * stepDir.y, stoneOther);
				--_nCapture[toInt(playerMove)];
			}
			if (RMI.captured(dir, StepDir::DirectionSign::NEGATIVE)) {
				_placeStoneAt(move.x - stepDir.x, move.y - stepDir.y, stoneOther);			
				_placeStoneAt(move.x - 2 * stepDir.x, move.y - 2 * stepDir.y, stoneOther);			
				--_nCapture[toInt(playerMove)];
			}
		}
	}
}

std::array<Move, Board::MinLenToWin> Board::getWinningLine(void) const
{
	std::array<Move, Board::MinLenToWin> line;
	line.fill(Move::InvalidMove);
	if (_winningPos == Move::InvalidMove || _winner == Stone::NONE)
		return (line);

	for (uint8_t iDir = 0; iDir < StepDir::nDirection; ++iDir) {
		const StepDir step = StepDir::DirectionVectors(
			static_cast<StepDir::Direction>(iDir));
		int startX = _winningPos.x;
		int startY = _winningPos.y;
		const int dx = static_cast<int>(step.x);
		const int dy = static_cast<int>(step.y);
		while (startX - dx >= 0 && startX - dx < BoardSize
			&& startY - dy >= 0 && startY - dy < BoardSize
			&& _board[startX - dx][startY - dy] == _winner) {
			startX -= dx;
			startY -= dy;
		}

		int length = 0;
		int winningIndex = 0;
		int x = startX;
		int y = startY;
		while (x >= 0 && x < BoardSize && y >= 0 && y < BoardSize
			&& _board[x][y] == _winner) {
			if (x == _winningPos.x && y == _winningPos.y)
				winningIndex = length;
			++length;
			x += dx;
			y += dy;
		}
		if (length < MinLenToWin)
			continue;

		int firstIndex = winningIndex - (MinLenToWin - 1);
		if (firstIndex < 0)
			firstIndex = 0;
		if (firstIndex > length - MinLenToWin)
			firstIndex = length - MinLenToWin;
		for (int i = 0; i < MinLenToWin; ++i) {
			line[i] = Move(static_cast<Board::size_t>(startX + dx * (firstIndex + i)),
				static_cast<Board::size_t>(startY + dy * (firstIndex + i)));
		}
		return (line);
	}
	return (line);
}

uint16_t Board::getCapture(PlayerID player) const {
	return (_nCapture[toInt(player)]);
}

void	Board::_updateNear(const Position pos, const int delta) {
	const size_t	xStart = (pos.x <= NearRange) ? 0 : pos.x - NearRange;
	const size_t	xEnd = pos.x + NearRange >= BoardSize ? BoardSize - 1 : pos.x + NearRange;

	const size_t	yStart = (pos.y <= NearRange) ? 0 : pos.y - NearRange;
	const size_t	yEnd = pos.y + NearRange >= BoardSize ? BoardSize - 1 : pos.y + NearRange;

	for (size_t x = xStart; x <= xEnd; ++x) {
		for (size_t y = yStart; y <= yEnd; ++y) {
			if (x == pos.x && y == pos.y)
				continue ;
			_near[x][y] = static_cast<uint8_t>(_near[x][y] + delta);

		}
	}
}

// Generate all legal moves for a player, return the number of moves generated: 
// We only generate moves that are near existing stones
// Near contains the number of stones near a position, if near == 0 we don't generate the move
// nStone is the number of stones on the board, if nStone == 0 we generate the center move
// out contains the generated moves, it must be large enough to hold all moves
int	Board::generateMoves(const PlayerID player, Move out[]) const {
	if (_nStone[0] + _nStone[1] == 0) {
		out[0] = Move(BoardSize / 2, BoardSize / 2);
		return (1);
	}

	int	count = 0;
	for (size_t x = 0; x < BoardSize; ++x) {
		for (size_t y = 0; y < BoardSize; ++y) {
			if (_board[x][y] != Stone::NONE || _near[x][y] == 0)
				continue ;
			const Move	move(x, y);
			if (isMoveLegal(move, player))
				out[count++] = move;
		}
	}
	return (count);
}
