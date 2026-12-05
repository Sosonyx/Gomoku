template <typename Arr, typename LenFn>
static void	initBoardView(Arr &arr, LenFn lenOf) {
	constexpr int	S = static_cast<int>(Board::BoardSize) + 2;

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
	initBoardView(_arr, [](int, int) { return (Board::BoardSize); });
}

template <>
inline BoardView<StepDir::Direction::VERTICAL>::BoardView(void) {
	initBoardView(_arr, [](int, int) { return (Board::BoardSize); });
}

// (1, 1) : x - y constant, la diagonale compte N - |x - y| cases
template <>
inline BoardView<StepDir::Direction::PLUS_DIAG>::BoardView(void) {
	initBoardView(_arr, [](int x, int y) { return (Board::BoardSize - std::abs(x - y)); });
}

// (1, -1) : x + y constant, la diagonale compte N - |x + y - (N - 1)| cases
template <>
inline BoardView<StepDir::Direction::MINUS_DIAG>::BoardView(void) {
	initBoardView(_arr, [](int x, int y) { return (Board::BoardSize - std::abs(x + y - (Board::BoardSize - 1))); });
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
