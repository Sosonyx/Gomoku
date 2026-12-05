#pragma once

#include <cstdint>
#include <stdexcept>

enum PlayerType : uint8_t 
{
	AI = 0,
	HUMAN = 1
};

enum class PlayerID : uint8_t 
{
	P1 = 0,
	P2 = 1,
};

enum class Stone : uint8_t 
{
	P1 = static_cast<uint8_t>(PlayerID::P1),
	P2 = static_cast<uint8_t>(PlayerID::P2),
	NONE,
	WALL
};

static inline constexpr
PlayerID	getOther(const PlayerID id) {
	return (id == PlayerID::P1 ? PlayerID::P2 : PlayerID::P1);
}

static inline constexpr
PlayerID	toPlayer(const Stone stone) {
	if (stone == Stone::NONE)
		throw (std::runtime_error("toPlayer called with Stone::NONE"));
	return (stone == Stone::P1 ? PlayerID::P1 : PlayerID::P2);
}

static inline constexpr
int	toInt(const PlayerID id) {
	return (id == PlayerID::P1 ? 0 : 1);
}

static inline constexpr
Stone	toStone(const PlayerID id) {
	return (id == PlayerID::P1 ? Stone::P1 : Stone::P2);
}

static inline constexpr
Stone	getOther(const Stone stone) {
	return (stone == Stone::P1 ? Stone::P2 : Stone::P1);
}
