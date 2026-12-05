#pragma once

// Gaby min max -- subject to change

#include <cstdint>

#include "board/Move.hpp"
#include "board/Board.hpp"
#include "core/Enums.hpp"
#include "analysis/ScoringWeights.hpp"

// Meilleur coup de `player`, en cherchant `maxDepth` coups a l'avance (negamax + alpha-beta)
Move	getBestMove(Board boardCpy, PlayerID player, uint64_t maxDepth);

