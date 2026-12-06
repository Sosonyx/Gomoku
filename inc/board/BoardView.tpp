template <typename Arr, typename LenFn>
static void	initBoardView(Arr &arr, LenFn lenOf) {
	constexpr int	S = static_cast<int>(BoardConfig::BoardSize) + 2;

	for (int x = 0; x < S; ++x) {
		for (int y = 0; y < S; ++y) {
			StoneAligment	&cell = arr[x][y];

			if (x == 0 || y == 0 || x == S - 1 || y == S - 1) {	// marge
				cell.stone = Stone::WALL;
				cell.len = 0;
			} else {											// plateau
				cell.stone = Stone::NONE;
				cell.len = lenOf(x - 1, y - 1);
			}
		}
	}
}

template <>
inline BoardView<StepDir::Direction::HORIZONTAL>::BoardView(void) {
	initBoardView(_arr, [](int, int) { return (BoardConfig::BoardSize); });
}

template <>
inline BoardView<StepDir::Direction::VERTICAL>::BoardView(void) {
	initBoardView(_arr, [](int, int) { return (BoardConfig::BoardSize); });
}

// (1, 1) : x - y constant, la diagonale compte N - |x - y| cases
template <>
inline BoardView<StepDir::Direction::PLUS_DIAG>::BoardView(void) {
	initBoardView(_arr, [](int x, int y) { return (BoardConfig::BoardSize - std::abs(x - y)); });
}

// (1, -1) : x + y constant, la diagonale compte N - |x + y - (N - 1)| cases
template <>
inline BoardView<StepDir::Direction::MINUS_DIAG>::BoardView(void) {
	initBoardView(_arr, [](int x, int y) { return (BoardConfig::BoardSize - std::abs(x + y - (BoardConfig::BoardSize - 1))); });
}

template<StepDir::Direction Dir>	// Remove an existing one
void	BoardView<Dir>::_remove(Position pos, Stone oldStone) {
	ssize_t	L = 0;
	ssize_t	R = 0;

	while (atStep(pos, -(L + 1)).stone == oldStone)	++L;
	while (atStep(pos,   R + 1 ).stone == oldStone)	++R;
	for (ssize_t k = 1; k <= L; ++k)	atStep(pos, -k).len = L;
	for (ssize_t k = 1; k <= R; ++k)	atStep(pos,  k).len = R;

	const size_t eL = (atStep(pos, -1).stone == Stone::NONE) ? atStep(pos, -1).len : 0;
	const size_t eR = (atStep(pos,  1).stone == Stone::NONE) ? atStep(pos,  1).len : 0;
	const size_t  en = 1 + eL + eR;

	atStep(pos, 0).stone = Stone::NONE;
	for (ssize_t k = -eL; k <= eR; ++k)
		atStep(pos, k).len = en;
}

template<StepDir::Direction Dir>
void	BoardView<Dir>::_add(Position pos, Stone newStone) {
	ssize_t eL = 0, eR = 0;

	// Reajust the len of the sides
	while (atStep(pos, -(eL + 1)).stone == Stone::NONE) ++eL;
	while (atStep(pos,   eR + 1 ).stone == Stone::NONE) ++eR;
	for (ssize_t k = 1; k <= eL; ++k) atStep(pos, -k).len = eL;
	for (ssize_t k = 1; k <= eR; ++k) atStep(pos,  k).len = eR;

	const ssize_t L = (atStep(pos, -1).stone == newStone) ? atStep(pos, -1).len : 0;
	const ssize_t R = (atStep(pos,  1).stone == newStone) ? atStep(pos,  1).len : 0;
	const size_t  n = 1 + L + R;

	atStep(pos, 0).stone = newStone;
	for (ssize_t k = -L; k <= R; ++k)
		atStep(pos, k).len = n;
}

template<StepDir::Direction Dir>
void	BoardView<Dir>::_update(Position pos, Stone newStone) {
	const Stone	stoneAt = at(pos).stone;

	if (stoneAt == Stone::WALL || stoneAt == newStone)
		return ;
	if (newStone == Stone::NONE) {
		_remove(pos, stoneAt);
	} else if (stoneAt == Stone::NONE) {
		_add(pos, newStone);
	}
}

template<StepDir::Direction Dir>
bool	BoardView<Dir>::makesCapture2(DirSign dirSign, Position pos, PlayerID player) const {
	if (at(pos).stone != Stone::NONE)
		return (false);

	const ssize_t	stepDirection = (dirSign == DirSign::POSITIVE) ? 1 : -1;

	// if 2 in the dir
	if (atStep(pos, stepDirection) != StoneAligment{toStone(getOther(player)), 2})
		return (false);
	if (atStep(pos, 3 * stepDirection).stone != toStone(player))
		return (false);
	
	return (true);
}

template<StepDir::Direction Dir>
bool	BoardView<Dir>::makesCapture2(DirSign dirSign, Position pos) const {
	const Stone	stoneAt = at(pos).stone;

	if (stoneAt != Stone::P1 && stoneAt != Stone::P2)
		return (false);

	const Stone		stoneOpp = getOther(stoneAt);
	const ssize_t	stepDirection = (dirSign == DirSign::POSITIVE) ? 1 : -1;

	if (atStep(pos, stepDirection) != StoneAligment{stoneOpp, 2})
		return (false);
	if (atStep(pos, 3 * stepDirection).stone != stoneAt)
		return (false);
	
	return (true);
}


template<StepDir::Direction Dir>
bool	BoardView<Dir>::isFree4(Position pos)	const {
	const StoneAligment atPos = at(pos);

	if (atPos.stone == Stone::NONE || atPos.len != BoardConfig::MinLenToWin - 1)
		return (false);

	return (atStep(pos, _stepToNextAlign(pos, atPos.stone, -1)).stone == Stone::NONE
			&& atStep(pos, _stepToNextAlign(pos, atPos.stone,  1)).stone == Stone::NONE);
}

template<StepDir::Direction Dir>
bool	BoardView<Dir>::isFree4(Position pos, PlayerID player)	const {
	if (getCreated(pos, player) != BoardConfig::MinLenToWin - 1)
		return (false);

	const Stone stone = toStone(player);
	return (atStep(pos, _stepToNextAlign(pos, stone, -1)).stone == Stone::NONE
			&& atStep(pos, _stepToNextAlign(pos, stone,  1)).stone == Stone::NONE);
}

// ⬜🟥🟥🟥⬜⬜
// ⬜🟥🟥⬜🟥⬜
// ⬜🟥⬜🟥🟥⬜
// pStep is the number of step until the next allignment , nStep is the same in the other dirSign
// Needs to be called twice with pStep and nStep inverted to check the mirror matches
template<StepDir::Direction Dir>
bool    BoardView<Dir>::_MakesFree3(const Position pos, const ssize_t pStep, const ssize_t nStep,
			const Stone pStone, const size_t groupLen) const {
	constexpr size_t nStoneForPaterns = BoardConfig::MinLenToWin - 2;   // 3

	if (groupLen == 0 || groupLen > nStoneForPaterns)
		return (false);
		
	// Il faut des alignements vides des 2 cotes
	if (atStep(pos, pStep).stone != Stone::NONE || atStep(pos, nStep).stone != Stone::NONE)
		return (false);

	const ssize_t	sign = (pStep > 0) ? 1 : -1;
	// La case apres celle apres notre alignement (la 2eme vide)
	const Stone		afterEnd = atStep(pos, pStep + sign).stone;

	// ⬜🟥🟥🟥⬜⬜ : 3 pierres, il faut au moins 2 cases libres de ce côté
	if (groupLen == nStoneForPaterns)
		return (afterEnd == Stone::NONE);

	// ⬜🟥🟥⬜🟥⬜ et ⬜🟥⬜🟥🟥⬜ : exactement 1 case libre, puis `missing` pierres, puis une case libre
	const StoneAligment	block = atStep(pos, pStep + sign);
	const size_t	missing = nStoneForPaterns - groupLen;

	if (block.stone != pStone || block.len != missing)
		return (false);
	return (atStep(pos, pStep + sign * (1 + static_cast<ssize_t>(missing))).stone == Stone::NONE);
}

template<StepDir::Direction Dir>
bool	BoardView<Dir>::isFree3(Position pos)	const {
	const StoneAligment		allignStone = at(pos);

	if (allignStone.stone == Stone::NONE)
		return (false);

	const ssize_t	pStep = _stepToNextAlign(pos, allignStone.stone, DirectionSign::POSITIVE);
	const ssize_t	nStep = _stepToNextAlign(pos, allignStone.stone, DirectionSign::NEGATIVE);

	return (_MakesFree3(pos, pStep, nStep, allignStone.stone, allignStone.len)
			|| _MakesFree3(pos, nStep, pStep, allignStone.stone, allignStone.len));
}

template<StepDir::Direction Dir>
bool	BoardView<Dir>::isFree3(Position pos, PlayerID player)	const {
	if (at(pos).stone != Stone::NONE)
		return (false);

	const Stone		pStone = toStone(player);
	const size_t	groupLen = getCreated(pos, player);	
	const ssize_t	pStep = _stepToNextAlign(pos, pStone, DirectionSign::POSITIVE);
	const ssize_t	nStep = _stepToNextAlign(pos, pStone, DirectionSign::NEGATIVE);


	return (_MakesFree3(pos, pStep, nStep, pStone, groupLen)
			|| _MakesFree3(pos, nStep, pStep, pStone, groupLen));
}
