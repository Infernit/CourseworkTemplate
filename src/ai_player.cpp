#include "ai_player.h"
#include "game_parameters.h"
#include "player.h"
#include "board.h"
#include <iostream>
#include <string>
#include <algorithm>

//turns a card into readable text
static std::string cardName(Card& card) {
	return GameParameters::cardNames[card.getCardRank()] + " of " +
		GameParameters::suitNames[card.getCardSuit().getSuitName()];
}

// Tuning values for the AI. Changing these changes how it plays.
static const float KILL_BONUS = 5.0f;          // Extra value for finishing off an enemy card.
static const float DEFEND_BONUS = 10.0f;       // Extra value for placing a club when the AI has none.
static const float SPECIAL_CARD_SCORE = 6.0f;  // Flat value for face cards and 11 aces with unique effects.
static const float SHIELD_VALUE = 0.3f;        // How much a diamond buff is worth just as protection.
static const float DEBUFF_TURNS = 2.0f;        // How many turns a spade's debuff lasts.
static const int MAX_MOVES_PER_TURN = 30;      // Safety limit so a turn can never go on forever.
static const float PLAYER_DAMAGE_WEIGHT = 2.0f;    // How much damage to the player is worth, compared to card damage.
static const float WINNING_MOVE_SCORE = 1000.0f;   // An attack that wins the game beats everything.

// How much a card will actually deal (clubs) or heal (hearts),
// including diamond buffs and spade debuffs on it.
static float effectStrength(Card& card) {
	return (card.getCardEffect().getValue() + card.getEffectIncreases()) * card.getDamageDecrease();
}

// Face cards, and aces once they become 11 aces, have unique effects.
static bool isSpecialCard(Card& card) {
	return card.getCardRank() >= 11 ||
		(card.getCardRank() == 1 && GameSystem::getMaxEnergy() >= 11);
}

bool AIPlayer::makeOneMove(Player* self, Player* opponent, Board* board) {
	if (_movesThisTurn == 0) {
		std::cout << "AI turn started. Energy: " << self->getCurrentEnergy() << std::endl;
	}

	// Safety: never make more than this many moves in one turn.
	if (_movesThisTurn >= MAX_MOVES_PER_TURN) {
		_movesThisTurn = 0;
		return false;
	}

	AIGoals goals = calculateGoals(self, opponent, board);
	std::vector<AIMove> moves = generateMoves(self, board);

	std::cout << "Goals - destroy: " << goals.destroyEnemyCards
		<< ", protect: " << goals.protectOwnCards
		<< ", build: " << goals.buildBoard
		<< ", defend: " << goals.defendSelf
		<< ", opponent: " << goals.damageOpponent << std::endl;

	// Score every move against the goals.
	for (int i = 0; i < moves.size(); i++) {
		moves[i].score = scoreMove(moves[i], goals, self, opponent, board);
	}

	// Put the best moves first.
	std::sort(moves.begin(), moves.end(), [](const AIMove& a, const AIMove& b) {
		return a.score > b.score;
		});

	// Try the moves from best to worst until one works.
	for (int i = 0; i < moves.size(); i++) {
		// Moves that don't help any goal aren't worth making.
		if (moves[i].score <= 0.0f) {
			break;
		}

		if (executeMove(moves[i], self, opponent, board)) {
			std::cout << "   (score " << moves[i].score << ")" << std::endl;
			_movesThisTurn++;
			return true;
		}
	}

	// Nothing worth doing, so the AI's turn is over.
	_movesThisTurn = 0;
	return false;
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
		// Clubs can attack the opponent directly if the opponent has no clubs to block.
		if (isClub && board->getIsEnemyAttackable(self)) {
			moves.push_back({ AIMoveType::AttackPlayer, i, -1, true });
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

	if (move.type == AIMoveType::AttackPlayer) {
		if (move.cardIndex >= (int)friendly.size()) {
			return false;
		}

		Card& card = friendly[move.cardIndex];
		std::string name = cardName(card);

		// No target card means "apply the card to the opponent player".
		bool used = board->playCardRankAndSuit(self, opponent, card);

		if (used) {
			std::cout << "AI attacked the player with " << name
				<< ". Player health: " << opponent->getHealth() << std::endl;
		}

		return used;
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

AIGoals AIPlayer::calculateGoals(Player* self, Player* opponent, Board* board) {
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

	// Damage opponent: always worth something, more urgent the closer they are to losing.
	float opponentHealthLost = 1.0f - (float)opponent->getHealth() / GameParameters::maxPlayerHealth;
	goals.damageOpponent = 0.5f + 0.5f * opponentHealthLost;

	return goals;
}

float AIPlayer::scoreMove(const AIMove& move, const AIGoals& goals, Player* self, Player* opponent, Board* board) {
	std::vector<Card>& hand = self->getHandRef();
	std::vector<Card>& friendly = board->getFriendlyCards(self);
	std::vector<Card>& enemy = board->getEnemyCards(self);

	// A club attacking the opponent directly.
	if (move.type == AIMoveType::AttackPlayer) {
		float damage = effectStrength(friendly[move.cardIndex]);

		// If this attack wins the game, nothing else matters.
		if (damage >= opponent->getHealth()) {
			return WINNING_MOVE_SCORE;
		}

		return goals.damageOpponent * damage * PLAYER_DAMAGE_WEIGHT;
	}

	// Moves using a card already on the AI's board.
	if (move.type == AIMoveType::UseBoardCard) {
		Card& user = friendly[move.cardIndex];

		if (move.targetIsEnemy) {
			// A club attacking an enemy card.
			Card& target = enemy[move.targetIndex];
			float damage = effectStrength(user);
			float toughness = target.getCardHealth() + target.getOverhealth() + target.getEffectIncreases();
			float score = goals.destroyEnemyCards * std::min(damage, toughness);

			if (damage >= toughness) {
				// A kill removes the card for good, and killing a club also stops its attacks.
				float threat = (target.getCardSuit().getSuitName() == clubs) ? effectStrength(target) : 0.0f;
				score += goals.destroyEnemyCards * (KILL_BONUS + threat);
			}

			return score;
		}
		else {
			// A heart healing a friendly card. Only worth it if the target is damaged.
			Card& target = friendly[move.targetIndex];

			if (!target.getIsHealable()) {
				return 0.0f;
			}

			float missing = (float)(target.getCardMaxHealth() - target.getCardHealth());
			float healed = std::min(effectStrength(user), missing);

			return (0.5f + goals.protectOwnCards) * healed;
		}
	}

	// Otherwise the move plays a card from the hand. (Only reading it here, so a reference is fine.)
	Card& card = hand[move.cardIndex];
	SuitName suit = card.getCardSuit().getSuitName();

	// A heart or club placed onto the AI's board.
	if (move.targetIndex == -1) {
		float value = card.getCardMaxHealth() * 0.5f + effectStrength(card);
		float score = goals.buildBoard * value;

		// A club also stops the AI being attacked directly.
		if (suit == clubs) {
			score += goals.defendSelf * DEFEND_BONUS;
		}

		return score;
	}

	// Face cards and 11 aces have unique effects that are hard to value, so use a flat score.
	if (isSpecialCard(card)) {
		return SPECIAL_CARD_SCORE;
	}

	if (suit == diamonds) {
		Card& target = friendly[move.targetIndex];
		float buff = card.getCardEffect().getValue();

		// The buff always acts as a shield against damage...
		float score = SHIELD_VALUE * buff;

		// ...and is worth more on a club that can attack this turn.
		if (target.getCardSuit().getSuitName() == clubs && target.getIsUsable()) {
			score += goals.destroyEnemyCards * buff;
		}

		return score;
	}

	// Spades reduce an enemy card's damage, so they're only useful on clubs.
	Card& target = enemy[move.targetIndex];

	if (target.getCardSuit().getSuitName() != clubs) {
		return 0.0f;
	}

	float percent = std::min(card.getCardEffect().getValue(), 1.0f);
	float prevented = effectStrength(target) * percent;

	return (0.5f + goals.protectOwnCards) * prevented * DEBUFF_TURNS;
}