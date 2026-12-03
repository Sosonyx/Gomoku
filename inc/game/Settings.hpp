#pragma once

#include <cstdint>

enum	GameMode: uint8_t
{
	Normal,
	Swap,
	Swap2
};

struct Settings
{
	GameMode	gameMode 	= GameMode::Normal; 
	bool		capture2 	= true;
	bool		free3		= true;

	Settings	&operator=(const Settings &other) = default;
};
