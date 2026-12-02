#pragma once
#include <vector>

class Player;
class Board;
class Card;

/// the kinds of move the ai can make
enum class AIMoveType {
	PlayFromHand,   // play a card from the hand
	UseBoardCard    // attack or heal with a card already on the AI's board
};

/// one possible move the AI could make this turn
struct AIMove {
	AIMoveType type;
	int cardIndex;       // position of the card in the hand, or on the AI's board
	int targetIndex;     // position of the target card, or -1 if no target is needed
	bool targetIsEnemy;  // true if the target is on the opponent's board
	float score = 0.0f;  // How good this move is, worked out by scoreMove.
};

/// How urgent each of the AI's goals is right now, from 0 (not at all) to 1 (very).
struct AIGoals {
	float destroyEnemyCards;  // Get rid of the opponent's cards.
	float protectOwnCards;    // Keep the AI's damaged cards alive.
	float buildBoard;         // Get more cards onto the AI's board.
	float defendSelf;         // Keep a club on the board so the AI can't be attacked directly.
};

/// controls a player automatically when they are set as ai
class AIPlayer {
public:
	/// makes all of the ai's moves for its turn
	void takeTurn(Player* self, Player* opponent, Board* board);

private:
	/// lists every legal move the AI could make right now
	std::vector<AIMove> generateMoves(Player* self, Board* board);

	/// carries out one move. Returns true if it worked
	bool executeMove(const AIMove& move, Player* self, Player* opponent, Board* board);

	/// Works out how urgent each goal is from the current state of the game.
	AIGoals calculateGoals(Player* self, Board* board);

	/// Scores a move by how much it helps the AI's current goals.
	float scoreMove(const AIMove& move, const AIGoals& goals, Player* self, Board* board);
};