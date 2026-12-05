#pragma once

// Gaby min max -- subject to change

#include <cstdint>

#include "board/Move.hpp"
#include "board/Board.hpp"
#include "core/Enums.hpp"
#include "analysis/ScoringWeights.hpp"

// Meilleur coup de `player`, en cherchant `maxDepth` coups a l'avance (negamax + alpha-beta)
Move	getBestMove(Board boardCpy, PlayerID player, uint64_t maxDepth);


// Profondeur du dernier niveau reellement termine par le dernier getBestMove (<= maxDepth si le temps a ete atteint)
uint64_t	getLastSearchDepth(void);
