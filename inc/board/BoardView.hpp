#pragma once

#include <ranges>

#include "board/Direction.hpp"
#include "board/BoardConfig.hpp"
#include "board/Move.hpp"

struct StoneAligment {
	using size_t = BoardConfig::size_t;

	Stone	stone = Stone::NONE;
	size_t	len = 1;

	bool	operator!=(const StoneAligment &) const = default;
	bool	operator==(const StoneAligment &) const = default;
};

static_assert(sizeof(StoneAligment) == 2);
static_assert(std::is_trivially_copyable_v<StoneAligment>);


template <StepDir::Direction Dir>
class BoardView {
	public:
		using 	ssize_t = BoardConfig::ssize_t;
		using 	size_t = BoardConfig::size_t;
		
		using 	Direction = StepDir::Direction;
		using	DirectionSign = StepDir::DirectionSign;
		using	DirSign = StepDir::DirectionSign;

		static constexpr StepDir	DirectionVector = StepDir::DirectionVectors(Dir);
		static constexpr size_t		BoardViewSize = BoardConfig::BoardSize + 2;

		static constexpr Direction		BVDirection = Dir;

	private:
		StoneAligment	_arr[BoardViewSize][BoardViewSize];
		
		// Update our cell len and our neighbours if they are of our new stone
		// void	_updateLen(const Position pos, const Stone stone);

		void	_remove(Position pos, Stone oldStone);
		void	_add(Position pos, Stone newStone);
		void	_update(Position pos, Stone newStone);

		inline StoneAligment	&atStep(const Position pos, const ssize_t nStep) {
			return (_arr[static_cast<int>(pos.x) + 1 + DirectionVector.x * static_cast<int>(nStep)]
                [static_cast<int>(pos.y) + 1 + DirectionVector.y * static_cast<int>(nStep)]);
		}
		inline StoneAligment	atStep(const Position pos, const ssize_t nStep) const {
			return (_arr[static_cast<int>(pos.x) + 1 + DirectionVector.x * static_cast<int>(nStep)]
                [static_cast<int>(pos.y) + 1 + DirectionVector.y * static_cast<int>(nStep)]);
		}
		
		inline StoneAligment	&at(const Position pos) {
			return (_arr[pos.x + 1][pos.y + 1]);
		}
		inline StoneAligment	at(const Position pos) const {
			return (_arr[pos.x + 1][pos.y + 1]);
		}

		// Get The next position in a direction that is not of stone type, starting at pos
		constexpr inline ssize_t	_stepToNextAlign(const Position start, Stone stone, ssize_t dirSign) const {
			ssize_t	step = dirSign;
			
			while (atStep(start, step).stone == stone)
				step += dirSign;
			return (step);
		}
		// Get The next position in a direction that is not of stone type, starting at pos
		constexpr inline ssize_t	_stepToNextAlign(const Position start, Stone stone, DirectionSign dirSign) const {
			return (_stepToNextAlign(start, stone, static_cast<ssize_t>((dirSign == DirSign::POSITIVE) ? 1 : -1)));
		}

		// pStep is the number of step until the next allignment , nStep is the same in the other dirSign
		// Needs to be called twice with pStep and nStep inverted to check the mirror matches
		bool	_MakesFree3(const Position pos, const ssize_t pStep, const ssize_t nStep,
				const Stone pStone, const size_t groupLen) const;


	public:
		BoardView(void);
		BoardView(const BoardView &other) = default;
		~BoardView(void) = default;
		BoardView &operator=(const BoardView &other) = default;

		inline StoneAligment	operator[](const size_t x, const size_t y) const {
			return (_arr[x + 1][y + 1]);
		}
		inline StoneAligment	operator[](const Position pos) const {
			return (_arr[pos.x + 1][pos.y + 1]);
		}

		inline void	update(size_t x, size_t y, Stone stone) {
			_update(Position(x, y), stone);
		};
		inline void	update(Position pos, Stone stone) {
			_update(pos, stone);
		};

		// Created len if player plays in this pos
		inline size_t	getCreated(Position pos, PlayerID player) const {
			if (at(pos).stone != Stone::NONE)
				return (0);
			
			const StoneAligment	leftAtPos = atStep(pos, 1);
			const StoneAligment	rightAtPos = atStep(pos, -1);
			const Stone	stone = toStone(player);
			size_t cLen = 1;

			if (leftAtPos.stone == stone)
				cLen += leftAtPos.len;
			if (rightAtPos.stone == stone)
				cLen += rightAtPos.len;
			return (cLen);
		}


		bool makesCapture2(DirSign dirSign, Position pos, PlayerID player) const;
		bool makesCapture2(DirSign dirSign, Position pos) const;

		// Is a position a win (move is already played)
		inline bool	isWin(Position pos) const {
			if (at(pos).stone == Stone::NONE)
				return (false);
			return (at(pos).len >= BoardConfig::MinLenToWin);
		}
		// Is a position a win if this player plays here
		inline bool	isWin(Position pos, PlayerID player) const {
			if (at(pos).stone != Stone::NONE)
				return (false);
			return (getCreated(pos, player) >= BoardConfig::MinLenToWin);
		}

		inline bool	isFree4OrWin(Position pos) const {
			return (isWin(pos) || isFree4(pos));
		}
		inline bool	isFree4OrWin(Position pos, PlayerID player) const {
			return (isWin(pos, player) || isFree4(pos, player));
		}

		bool	isFree4(Position pos)	const;
		bool	isFree4(Position pos, PlayerID player)	const;
		
		bool	isFree3(Position pos)	const;
		bool	isFree3(Position pos, PlayerID player)	const;

		inline bool	canBeCaptured(Position pos) const {
			const StoneAligment	allignAt = at(pos);

			if ((allignAt.stone != Stone::P1 && allignAt.stone != Stone::P2) || allignAt.len != 2)
				return (false);

			const Stone	opp = getOther(allignAt.stone);
			const Stone	nStone = atStep(pos, _stepToNextAlign(pos, allignAt.stone, -1)).stone;
			const Stone	pStone = atStep(pos, _stepToNextAlign(pos, allignAt.stone,  1)).stone;

			return ((nStone == opp && pStone == Stone::NONE) || (nStone == Stone::NONE && pStone == opp));
		}

		inline auto	getBreakableStonesWin(Position pos) const {
			const StoneAligment	c = at(pos);
			int					lo = 0, hi = 0;

			if ((c.stone == Stone::P1 || c.stone == Stone::P2) && c.len >= BoardConfig::MinLenToWin) {
				const int	first = _stepToNextAlign(pos, c.stone, -1) + 1;	// décalage de la 1re pierre du run
				const int	len = c.len, win = BoardConfig::MinLenToWin;

				lo = first + (len - win);
				hi = first + win;											// exclu
				if (lo >= hi)	lo = hi = 0;
			}
			return (std::views::iota(lo, hi) | std::views::transform([pos](int k) {
				return (Position(static_cast<Move::size_t>(pos.x + DirectionVector.x * k),
								static_cast<Move::size_t>(pos.y + DirectionVector.y * k)));
			}));
		}

		friend inline std::ostream &operator<<(std::ostream &os, const BoardView<Dir> &view) {
			auto _toBase36 = [](const unsigned n) noexcept -> char {
			return (n < 10 ? static_cast<char>('0' + n)
					: n < 36 ? static_cast<char>('a' + (n - 10))
					: '?');};
			constexpr const char *RESET = "\033[0m";

			for (BoardView::size_t y = 0; y < BoardView::BoardViewSize; ++y) {
				for (BoardView::size_t x = 0; x < BoardView::BoardViewSize; ++x) {
					const StoneAligment &cell = view._arr[x][y];
					const char          *bg;

					switch (cell.stone) {
						case Stone::WALL: bg = "\033[42m";  break ;     // vert
						case Stone::P1:   bg = "\033[44m";  break ;     // bleu
						case Stone::P2:   bg = "\033[41m";  break ;     // rouge
						default:          bg = ((x + y) % 2 == 0) ? "\033[100m"   // gris
																	: "\033[40m";   // noir
					}
					os << bg << "\033[97m"                              // fond + texte blanc vif
						<< _toBase36(static_cast<unsigned>(cell.len)) << ' '
						<< RESET;
				}
				os << '\n';
		}
		return (os);
	}
	
		template <typename F>
		inline void	forEachRun(F &&f) const {
			for (int x = 0; x < BoardConfig::BoardSize; ++x) {
				for (int y = 0; y < BoardConfig::BoardSize; ++y) {
					const Position		pos(static_cast<Move::size_t>(x), static_cast<Move::size_t>(y));
					const StoneAligment	c = at(pos);

					if (c.stone != Stone::P1 && c.stone != Stone::P2)
						continue ;

					const StoneAligment	b = atStep(pos, -1);
					if (b.stone == c.stone)							// pas le début du run
						continue ;

					const StoneAligment	a = atStep(pos, c.len);		// case juste après le run
					f(c.stone, static_cast<int>(c.len),
						(b.stone == Stone::NONE) ? static_cast<int>(b.len) : 0,
						(a.stone == Stone::NONE) ? static_cast<int>(a.len) : 0);
				}
			}
		}
};

#include "BoardView.tpp"
