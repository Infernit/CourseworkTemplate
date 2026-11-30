#pragma once

class Player;
class Board;
class Card;

/// Controls a player automatically when they are set as AI.
class AIPlayer {
public:
	/// Makes all of the AI's moves for its turn.
	void takeTurn(Player* self, Player* opponent, Board* board);
private:
	/// Tries to play one card from the hand. Returns true if it was played.
	bool tryPlayFromHand(Player* self, Player* opponent, Board* board, Card& card);

};