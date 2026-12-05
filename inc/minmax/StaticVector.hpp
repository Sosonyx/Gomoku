#pragma once

#include <cstdint>
#include <cstring>
#include "board/BoardConfig.hpp"

template <typename T, uint64_t capacity = BoardConfig::NBoardPositions>
class StaticVector {
	public:
		using size_t = uint64_t;
		using iterator = T *;
		using const_iterator = const T *;
		
	private:
		size_t	_size = 0;
		T		_arr[capacity] = {};

	public:
		~StaticVector(void) noexcept = default;
		StaticVector(void) noexcept = default;
		inline StaticVector(const StaticVector &other) noexcept = default;

		inline StaticVector	&operator=(const StaticVector &other) noexcept {
			const size_t	nSize = std::min(other._size, capacity);
		
			_size = nSize;
			std::memcpy(_arr, other._arr, sizeof(T) * nSize);
		};

		StaticVector(const T &item, size_t n) noexcept {
			n = std::min(n, capacity);
			for (size_t i = 0; i < n; ++i)
				_arr[i] = item;
			_size = n;
		};

		inline StaticVector::size_t	size(void) const noexcept {	return (_size);	}
		
		// Emptys the array
		inline void	empty(void) noexcept {	_size = 0;	}
		inline T	&push(const T &item) noexcept {
			if (_size < capacity) {
				_arr[_size] = item;
				++_size;
			} else {
				; //Handle / print
			}
			return (_arr[_size - 1]);
		}

		inline void	remove(uint64_t n) noexcept {
			if (n >= _size)
				return ;
			const uint64_t	rest = _size - n - 1;

			if (rest != 0) {
				std::memmove(&_arr[n], &_arr[n + 1], sizeof(T) * rest);
			}
			--_size;
		}

		inline void	resize(uint64_t nSize) noexcept {
			if (nSize >= _size)	return ;
			_size = std::min(capacity, nSize);
		}

		inline T	operator[](size_t n) const {	return (_arr[n]);	}
		inline T	&operator[](size_t n)		 {	return (_arr[n]);	}

		inline iterator begin(void) noexcept	{ return (_arr); }
		inline iterator end(void) noexcept		{ return (_arr + _size); }
		inline const_iterator begin() const noexcept	{ return (_arr); }
		inline const_iterator end() const noexcept	{ return (_arr + _size); }
};
