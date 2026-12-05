#include "board/Board.hpp"
#include "game/Game.hpp"
#include "analysis/LineView.hpp"
#include "board/RestoreMoveInfo.hpp"

#include <cstring>
#include <stdexcept>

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

	for (auto i = 0; i < LineView::nDirection; ++i) {
		LineView	LV(*this, static_cast<LineView::Direction>(i), pos);
		
		if (LV.isWin())
			return (getStoneAt(pos));
	}
	return (Stone::NONE);
}

void	Board::_iterOnWinPosition(void) {
	static constexpr size_t	IndexToCheckByCol[MinLenToWin] = {4, 1, 3, 0, 2};	// HardCoded ? care if MinLenToWin is changed

	for (auto x = 0; x < BoardSize; ++x) {
		for (auto y = IndexToCheckByCol[x % Board::MinLenToWin]; y < BoardSize; y += Board::MinLenToWin) {
			playStone(Position(x, y), PlayerID::P1);
		}
	}
	
}

// Check if we took the 5 aligned from previous play
bool	Board::_checkLastMoveWin(void) {
	if (_lastMoveWinner != Stone::NONE) {	// If last turn was winning for the other
		Stone checkAgain = _positionHas5(_lastMoveWinningPos);
		if (_lastMoveWinner == checkAgain) {	// Check again the winner position
			return (_setWinner(_lastMoveWinner));
		}
		_lastMoveWinner = Stone::NONE;
	}
	return (false);
}

// Check if we did a 5 that cannot be taken, if a 5 can be taken then store in in lastMoveWinner
bool	Board::_checkWinBy5(const Position pos, const PlayerID player) {
	bool	winCanBeCaptured = false;

	for (auto i = 0; i < LineView::nDirection; ++i) {
		const LineView	LV(*this, static_cast<LineView::Direction>(i), pos);

		if (LV.isWin()) {
			if (LV.winCanBeCaptured()) {
				winCanBeCaptured = true;	// Check next turn
			} else {
				return (_setWinner(player));
			}
		}
	}
	if (winCanBeCaptured) {
		_lastMoveWinner = toStone(player);
		_lastMoveWinningPos = pos;
	}
	return (false);
}

bool	Board::_checkWinByCapture(void) {
	{		// TODO: If can win by capture
		if (_nCapture[toInt(PlayerID::P1)] >= nCaptureToWin)	return (_setWinner(PlayerID::P1));
		if (_nCapture[toInt(PlayerID::P2)] >= nCaptureToWin)	return (_setWinner(PlayerID::P2));
	}
	return (_done);
}


bool	Board::_checkWinner(const Position pos, const PlayerID player) {
	// Todo: add can win by capture to settings
	// if can win by capture
	_checkLastMoveWin() || _checkWinBy5(pos, player) || _checkWinByCapture();
	return (_done);
}

// void	Board::_capture2(const Position pos, const PlayerID player, RestoreMoveInfo *pRMI) {
// 	if (!_settings.capture2)	return ;
	
// 	for (auto i = 0; i < LineView::nDirection; ++i) {
// 		const LineView::Direction	dir = static_cast<LineView::Direction>(i);
// 		const LineView	LV(*this, dir, pos);
	
// 		auto nView = LV.getViewNegative();
// 		auto pView = LV.getViewPositive();

// 		if (nView.makesCapture2(player)) {
// 			const StepDir	stepDirN = -LV.getStepDir();

// 			++_nCapture[toInt(player)];
// 			_placeStoneAt(pos.x + stepDirN.x, pos.y + stepDirN.y, Stone::NONE);			
// 			_placeStoneAt(pos.x + 2 * stepDirN.x, pos.y + 2 * stepDirN.y, Stone::NONE);
// 			if (pRMI != nullptr)	pRMI->addCapture(dir, LineView::DirectionSign::NEGATIVE);
// 		}
// 		if (pView.makesCapture2(player)) {
// 			const StepDir	stepDirP = LV.getStepDir();
			
// 			++_nCapture[toInt(player)];
// 			_placeStoneAt(pos.x + stepDirP.x, pos.y + stepDirP.y, Stone::NONE);			
// 			_placeStoneAt(pos.x + 2 * stepDirP.x, pos.y + 2 * stepDirP.y, Stone::NONE);			
// 			if (pRMI != nullptr)	pRMI->addCapture(dir, LineView::DirectionSign::POSITIVE);
// 		}
// 	}
// }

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

	for (auto i = 0; i < LineView::nDirection; ++i) {
		const LineView	LV(*this, static_cast<LineView::Direction>(i), move, player);

		if (LV.isFree4() || LV.isWin())	// If move makes a free win
			return (false);
		if (nFree3 < maxFree3 && LV.isFree3())
			++nFree3;
	}
	return (nFree3 >= maxFree3);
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

	if (RMI.captured())
	{
		const Move		move = RMI._move;
		const Stone		stoneOther = getOther(stoneMove);

		for (auto i = 0; i < LineView::nDirection; ++i) {
			const StepDir::Direction	dir = static_cast<LineView::Direction>(i);
			const StepDir	stepDir	= StepDir::DirectionVectors(dir);

			if (RMI.captured(dir, LineView::DirSign::POSITIVE)) {
				_placeStoneAt(move.x + stepDir.x, move.y + stepDir.y, stoneOther);			
				_placeStoneAt(move.x + 2 * stepDir.x, move.y + 2 * stepDir.y, stoneOther);
				--_nCapture[toInt(playerMove)];
			}
			if (RMI.captured(dir, LineView::DirSign::NEGATIVE)) {
				_placeStoneAt(move.x - stepDir.x, move.y - stepDir.y, stoneOther);			
				_placeStoneAt(move.x - 2 * stepDir.x, move.y - 2 * stepDir.y, stoneOther);			
				--_nCapture[toInt(playerMove)];
			}
		}
		// std::cout << *this;
	}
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

StaticVector<Move> &Board::generateAllMoves(StaticVector<Move> &allMoves) const {
	allMoves.empty();
	if (_nStone[0] + _nStone[1] == 0) {
		allMoves.push(Move(BoardSize / 2, BoardSize / 2));
	} else {
		for (size_t x = 0; x < BoardSize; ++x) {
			for (size_t y = 0; y < BoardSize; ++y) {
				if (_board[x][y] != Stone::NONE || _near[x][y] == 0)
					continue ;
				allMoves.push(Move(x, y));
			}
		}
	}
	return (allMoves);
}


StaticVector<Move> &Board::generateMoves(const PlayerID player, StaticVector<Move> &moves) const {
	moves.empty();
	if (_nStone[0] + _nStone[1] == 0) {
		moves.push(Move(BoardSize / 2, BoardSize / 2));
	} else {
		for (size_t x = 0; x < BoardSize; ++x) {
			for (size_t y = 0; y < BoardSize; ++y) {
				if (_board[x][y] != Stone::NONE || _near[x][y] == 0)
					continue ;

				const Move	move(x, y);
				if (isMoveLegal(move, player))
					moves.push(move);
			}
		}
	}
	return (moves);
}
