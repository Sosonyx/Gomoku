#pragma once

#include <cstdint>

enum	GameMode: uint8_t
{
	Normal,
	Swap,
	Swap2
};

enum class AIDifficulty : uint8_t
{
	Easy = 2,
	Medium = 5,
	Hard = 10
};

struct Settings
{
	GameMode	gameMode 	= GameMode::Normal; 
	bool		capture2 	= true;
	bool		free3		= true;
	AIDifficulty	aiDifficulty = AIDifficulty::Medium;

	Settings	&operator=(const Settings &other) = default;
};
