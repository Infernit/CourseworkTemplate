#include "ai_player.h"
#include "game_parameters.h"
#include "player.h"
#include "board.h"
#include <iostream>

void AIPlayer::takeTurn(Player* self, Player* opponent, Board* board) {
	std::cout << "AI turn started. Energy: " << self->getCurrentEnergy() << std::endl;

	bool playedACard = true;
	// Stops the loop running forever if something unexpected happens.
	int safetyLimit = 20;

	// Keep looking through the hand until a full pass plays nothing.
	while (playedACard && safetyLimit > 0) {
		playedACard = false;
		safetyLimit--;

		std::vector<Card>& hand = self->getHandRef();

		for (int i = 0; i < hand.size(); i++) {
			// Work on a copy, because playing a card rebuilds the hand.
			Card card = hand[i];

			// Skip cards the AI can't afford or has nowhere to play.
			if (!board->getCardHasTarget(self, &card)) {
				continue;
			}

			if (tryPlayFromHand(self, opponent, board, card)) {
				std::cout << "AI played " << GameParameters::cardNames[card.getCardRank()]
					<< " of " << GameParameters::suitNames[card.getCardSuit().getSuitName()]
					<< ". Energy left: " << self->getCurrentEnergy() << std::endl;

				playedACard = true;
				// The hand has changed, so start searching again from the beginning.
				break;
			}
		}
	}
}

bool AIPlayer::tryPlayFromHand(Player* self, Player* opponent, Board* board, Card& card) {
	// Hearts and clubs are placed onto the ai's own board.
	if (board->getCardCanBePlayedOnBoard(&card)) {
		return board->playCard(self, opponent, card);
	}

	// Diamonds target the Ai's own cards, spades target the opponent's.
	std::vector<Card>& targets = (card.getCardSuit().getSuitName() == diamonds)
		? board->getFriendlyCards(self)
		: board->getEnemyCards(self);

	if (targets.empty()) {
		return false;
	}

	return board->playCard(self, opponent, card, targets[0]);
}