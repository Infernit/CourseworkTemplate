#include "ai_player.h"
#include "game_parameters.h"
#include "player.h"
#include "board.h"
#include <iostream>
#include <string>

//turns a card into readable text
static std::string cardName(Card& card) {
	return GameParameters::cardNames[card.getCardRank()] + " of " +
		GameParameters::suitNames[card.getCardSuit().getSuitName()];
}

void AIPlayer::takeTurn(Player* self, Player* opponent, Board* board) {
	std::cout << "AI turn started. Energy: " << self->getCurrentEnergy() << std::endl;
	AIGoals goals = calculateGoals(self, board);
	std::cout << "Goals - destroy: " << goals.destroyEnemyCards
		<< ", protect: " << goals.protectOwnCards
		<< ", build: " << goals.buildBoard
		<< ", defend: " << goals.defendSelf << std::endl;

	//Stops the loop running forever if something unexpected happens
	int safetyLimit = 30;

	while (safetyLimit > 0) {
		safetyLimit--;

		// build the list fresh each time, because the last move changed the game.
		std::vector<AIMove> moves = generateMoves(self, board);

		// try the moves in order until one works.
		bool madeAMove = false;

		for (int i = 0; i < moves.size(); i++) {
			if (executeMove(moves[i], self, opponent, board)) {
				madeAMove = true;
				break;
			}
		}

		// Nothing worked, so the AI's turn is over.
		if (!madeAMove) {
			break;
		}
	}
}

std::vector<AIMove> AIPlayer::generateMoves(Player* self, Board* board) {
	std::vector<AIMove> moves;

	std::vector<Card>& hand = self->getHandRef();
	std::vector<Card>& friendly = board->getFriendlyCards(self);
	std::vector<Card>& enemy = board->getEnemyCards(self);

	// Cards in the hand.
	for (int i = 0; i < hand.size(); i++) {
		Card card = hand[i];

		// Skip cards the AI can't afford or has nowhere to play.
		if (!board->getCardHasTarget(self, &card)) {
			continue;
		}

		if (board->getCardCanBePlayedOnBoard(&card)) {
			// Hearts and clubs just go onto the AI's board, so they need no target.
			moves.push_back({ AIMoveType::PlayFromHand, i, -1, false });
		}
		else {
			// Diamonds can target any friendly card, spades any enemy card.
			bool isSpade = card.getCardSuit().getSuitName() == spades;
			std::vector<Card>& targets = isSpade ? enemy : friendly;

			for (int t = 0; t < targets.size(); t++) {
				moves.push_back({ AIMoveType::PlayFromHand, i, t, isSpade });
			}
		}
	}

	//Cards on the AI's board that haven't been used yet this turn.
	for (int i = 0; i < friendly.size(); i++) {
		if (!friendly[i].getIsUsable()) {
			continue;
		}

		// Clubs attack enemy cards, hearts heal friendly cards.
		bool isClub = friendly[i].getCardSuit().getSuitName() == clubs;
		std::vector<Card>& targets = isClub ? enemy : friendly;

		for (int t = 0; t < targets.size(); t++) {
			moves.push_back({ AIMoveType::UseBoardCard, i, t, isClub });
		}
	}

	return moves;
}

bool AIPlayer::executeMove(const AIMove& move, Player* self, Player* opponent, Board* board) {
	std::vector<Card>& hand = self->getHandRef();
	std::vector<Card>& friendly = board->getFriendlyCards(self);
	std::vector<Card>& enemy = board->getEnemyCards(self);
	std::vector<Card>& targets = move.targetIsEnemy ? enemy : friendly;

	// Make sure the target still exists before using it.
	if (move.targetIndex >= (int)targets.size()) {
		return false;
	}

	if (move.type == AIMoveType::PlayFromHand) {
		if (move.cardIndex >= (int)hand.size()) {
			return false;
		}

		// Copy the card, because playing it rebuilds the hand.
		Card card = hand[move.cardIndex];
		bool played;

		if (move.targetIndex == -1) {
			played = board->playCard(self, opponent, card);
		}
		else {
			played = board->playCard(self, opponent, card, targets[move.targetIndex]);
		}

		if (played) {
			std::cout << "AI played " << cardName(card) << " from hand. Energy left: "
				<< self->getCurrentEnergy() << std::endl;
		}

		return played;
	}
	else {
		if (move.cardIndex >= (int)friendly.size()) {
			return false;
		}

		// Use the real board card (not a copy) so the game marks it as used.
		Card& card = friendly[move.cardIndex];
		std::string name = cardName(card);

		bool used = board->playCardRankAndSuit(self, opponent, card, targets[move.targetIndex]);

		if (used) {
			std::cout << "AI used " << name << " from its board." << std::endl;
		}

		return used;
	}
}

AIGoals AIPlayer::calculateGoals(Player* self, Board* board) {
	std::vector<Card>& friendly = board->getFriendlyCards(self);
	std::vector<Card>& enemy = board->getEnemyCards(self);
	float boardSize = (float)GameParameters::boardSize;

	AIGoals goals;

	// Destroy enemy cards: more urgent the more cards the opponent has.
	if (enemy.empty()) {
		goals.destroyEnemyCards = 0.0f;
	}
	else {
		goals.destroyEnemyCards = 0.5f + 0.5f * (enemy.size() / boardSize);
	}

	// Protect own cards: how much health the AI's cards are missing overall.
	float missingHealth = 0.0f;
	float totalMaxHealth = 0.0f;
	bool hasClub = false;

	for (int i = 0; i < friendly.size(); i++) {
		missingHealth += friendly[i].getCardMaxHealth() - friendly[i].getCardHealth();
		totalMaxHealth += friendly[i].getCardMaxHealth();

		if (friendly[i].getCardSuit().getSuitName() == clubs) {
			hasClub = true;
		}
	}

	goals.protectOwnCards = (totalMaxHealth > 0) ? missingHealth / totalMaxHealth : 0.0f;

	// Build board: more urgent the emptier the AI's board is.
	goals.buildBoard = 1.0f - (friendly.size() / boardSize);

	// Defend self: without a club on the board the AI can be attacked directly.
	// This matters more the lower the AI's health is.
	if (hasClub) {
		goals.defendSelf = 0.0f;
	}
	else {
		float healthLost = 1.0f - (float)self->getHealth() / GameParameters::maxPlayerHealth;
		goals.defendSelf = 0.5f + 0.5f * healthLost;
	}

	return goals;
}