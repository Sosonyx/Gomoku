#pragma once

// #include "analysis/LineView.hpp"
#include "analysis/Direction.hpp"
#include "board/BoardConfig.hpp"
#include "board/Move.hpp"

struct StoneAligment {
	using size_t = BoardConfig::size_t;

	Stone	stone = Stone::NONE;
	size_t	len = 1;

	bool	operator!=(const StoneAligment &) const = default;
	bool	operator==(const StoneAligment &) const = default;
};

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
};

#include "BoardView.tpp"
