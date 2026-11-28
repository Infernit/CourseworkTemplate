#include "deck.h"
#include "card.h"
#include "suit.h"
#include "game_parameters.h"
#include <vector>
#include <random>

using params = GameParameters;

Deck::Deck() {
	populateSuits();
	populateDeck(GameSystem::getMaxEnergy());
};

int Deck::getCardCount() {
	return _cards.size();
}

std::vector<Card> Deck::getCards() {
	return _cards;
}

std::vector<Card> Deck::getDrawnCards() {
	return _drawnCards;
}

void Deck::eraseAt(int index) {
	_drawnCards.erase(_drawnCards.begin() + index);
}

Card Deck::drawNextCard(std::vector<Card>& hand) {
	//Best i can do for now
	if (_cards.size() == 0) {
		Card card;
		return card;
	}

	Card card;
	int spellCount = 0;
	int minionCount = 0;

	for (int i = 0; i < hand.size(); i++) {
		if (hand.at(i).getCardSuit().getSuitName() == clubs || hand.at(i).getCardSuit().getSuitName() == hearts) {
			minionCount++;
		}
		else {
			spellCount++;
		}
	}

	if (spellCount > minionCount) {
		for (int i = 0; i < _cards.size(); i++) {
			if (_cards[i].getCardSuit().getSuitName() == clubs || _cards[i].getCardSuit().getSuitName() == hearts) {
				card = _cards[i];
				_cards.erase(_cards.begin() + i);
				break;
			}

			if (i == _cards.size() - 1) {
				card = _cards[0];
				_cards.erase(_cards.begin());
			}
		}
	}
	else if (minionCount > spellCount) {
		for (int i = 0; i < _cards.size(); i++) {
			if (_cards[i].getCardSuit().getSuitName() == diamonds || _cards[i].getCardSuit().getSuitName() == spades) {
				card = _cards[i];
				_cards.erase(_cards.begin() + i);
				break;
			}

			if (i == _cards.size() - 1) {
				card = _cards[0];
				_cards.erase(_cards.begin());
			}
		}
	}
	else {
		card = _cards[0];
		_cards.erase(_cards.begin());
	}
	
	_drawnCards.push_back(card);

	return card;

}

void Deck::shuffleDeck() {
	//Might be complicated
	
	std::vector<int> possibleIndexes(_cards.size());

	for (int i = 0; i < _cards.size(); i++) {
		possibleIndexes[i] = i;
	}

	// Get a different random number each time the program runs
	std::random_device random;
	std::mt19937 rng(random());

	std::vector<Card> cards(_cards.size());

	for (int i = 0; i < _cards.size(); i++) {
		std::uniform_int_distribution<> dis(0, possibleIndexes.size() - 1);

		int randomNum = possibleIndexes[dis(rng)];

		// Remove index from possible indexes as it has been assigned
		possibleIndexes.erase(std::remove(possibleIndexes.begin(), possibleIndexes.end(), randomNum), possibleIndexes.end());
		cards[randomNum] = _cards[i];
	}

	_cards = cards;
}

void Deck::setMaxEnergy(int value) {
	populateDeck(value);
}


void Deck::populateDeck(int maxEnergy) {
	std::vector<Card> cards(0);
	bool flag = false;

	//Loop through every suit
	for (int i = 0; i < _suits.size(); i++) {
		//Loop through all ranks up to current max energy
		for (int j = 0; j < (maxEnergy >= 10 ? 13 : maxEnergy); j++) {
			//Check if card has previously been drawn
			for (int k = 0; k < _drawnCards.size(); k++) {
				if (_drawnCards[k].getCardSuit().getSuitName() == i + 1 && _drawnCards[k].getCardRank() == j + 1) {
					flag = true;
				}
			}
			//Add card to cards if not already been drawn
			if (!flag) {
				Card card(_suits[i], j + 1);
				cards.push_back(card);
			}
			flag = false;
		}
	}

	_cards = cards;
}

void Deck::populateSuits() {
	std::vector<Suit> suits(4);

	Suit hearts(hearts, params::getHeartEffect());
	suits[0] = hearts;
	Suit diamonds(diamonds, params::getDiamondEffect());
	suits[1] = diamonds;
	Suit clubs(clubs, params::getClubEffect());
	suits[2] = clubs;
	Suit spades(spades, params::getSpadeEffect());
	suits[3] = spades;

	_suits = suits;
}

// To string for the class for test printing
std::string Deck::toString() {
	std::string cardsString = "";
	for (Card card : _cards) {
		cardsString += card.toString() + ", ";
	}

	return "Deck Size: " + std::to_string(_cards.size()) + ", Cards: [" + cardsString + "]";
}

void Deck::turnAcesInto11Aces()
{
	for (int i = 0; i < _cards.size(); i++) {
		if (_cards[i].getCardRank() == 1) {
			_cards[i].setCardEnergyCost(11);

			_cards[i].setCardHealth((_cards[i].getCardSuit().getSuitName() == clubs ? 22 : 11) - (_cards[i].getCardMaxHealth() - _cards[i].getCardHealth()));

			_cards[i].setMaxHealth((_cards[i].getCardSuit().getSuitName() == clubs ? 22 : 11));
		}
	}
}
