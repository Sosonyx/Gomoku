#pragma once

// Gaby min max -- subject to change

#include "board/Move.hpp"
#include "board/Board.hpp"
#include "core/Enums.hpp"
#include "analysis/ScoringWeights.hpp"



Move	getBestMove(Board boardCpy, PlayerID player);

