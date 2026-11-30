#include "ai_player.h"
#include "game_parameters.h"
#include "player.h"
#include "board.h"
#include <iostream>

void AIPlayer::takeTurn(Player* self, Player* opponent, Board* board) {
	std::cout << "AI turn started. Energy: " << self->getCurrentEnergy() << std::endl;

	// AI moves will go here.
}