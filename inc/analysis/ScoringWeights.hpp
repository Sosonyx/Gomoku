#pragma once

#include <cstdint>
#include "board/BoardConfig.hpp"

// TO ADAPT WHILE PLAYING

namespace ScoringWeights {
    // Win lose
	using ScoreType = std::int32_t;
    constexpr ScoreType Win = 1'000'000;
    constexpr ScoreType Lose = -Win;

    // Open position score
    constexpr ScoreType Free4 = Win / 2;
    constexpr ScoreType Free3 = 10000;
    constexpr ScoreType Free2 = 1000;
    constexpr ScoreType Free1 = 400;

    // Half blocked position score
    constexpr ScoreType HalfBlocked4 = Win / 4;
    constexpr ScoreType HalfBlocked3 = 1000;
    constexpr ScoreType HalfBlocked2 = 100;
    constexpr ScoreType HalfBlocked1 = 7;

    // Facteur du trait : multiplie le score des alignements du joueur qui a LE TRAIT (c'est a lui de jouer).
    // Idee : une ouverte de 3 avec le trait devient une ouverte de 4 au prochain coup, un 4 avec le trait gagne tout de suite.
    // Indice = longueur de l'alignement (1..4). 1 = pas de bonus. Les alignements de l'adversaire ne sont jamais multiplies.
    // Valeurs mesurees en duels (profondeur 4 et 6, 120 parties chacune, contre les memes poids sans facteur) :
    //   Free3 x3 + HalfBlocked4 x3 : 48-42 (prof 4) et 49-38 (prof 6)  -> retenu, petit gain
    //   Free3 x10 : 46-45 ; Free2 x2 : 37-53 ; HalfBlocked3 x2 : 31-50 ; ensemble 3/50/2/3 : 27-71  -> trop fort, a eviter
    // La recherche voit deja "3 ouvert + trait -> 4 ouvert" a 2 plies : un facteur trop grand fait double emploi.
    inline constexpr ScoreType TraitOpen[5]    = {1, 1, 1, 3, 1};	// ouvert des deux cotes
    inline constexpr ScoreType TraitHalf[5]    = {1, 1, 1, 1, 3};	// ouvert d'un seul cote

    // Capture score
    inline constexpr ScoreType CaptureScore[BoardConfig::nCaptureToWin + 1] = {
		0,
		100,
		1000,
		10000,
		ScoringWeights::Win / 4,
		ScoringWeights::Win
	};
}
