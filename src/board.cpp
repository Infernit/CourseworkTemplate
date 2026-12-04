#include "board.h"
#include <SFML/Graphics.hpp>
#include <iostream>

sf::Vector2f Board::pixelsToGrid(sf::Vector2f mousePos) {
	int gridX = static_cast<int>(mousePos.x) / GameParameters::tileWidth;
	int gridY = static_cast<int>(mousePos.y) / GameParameters::tileHeight;
	return sf::Vector2f(gridX, gridY);
}

sf::Vector2f Board::gridToPixels(int gridX, int gridY) {
	return sf::Vector2f(gridX * GameParameters::tileWidth, gridY * GameParameters::tileHeight);
}

sf::Vector2f Board::getCardPosition(sf::Sprite cardSprite) {
	// SFML sprites inherit from Transformable, so get position
	return Board::pixelsToGrid(cardSprite.getPosition());
}

Board::Board(GameSystem* system)  {
	_system = system;

	//Set both player's cards to empty.
	_playerBoardCards[1] = {};
	_playerBoardCards[2] = {};

	//Set graveyard cards to empty.
	_playerGraveyardCards[1] = {};
	_playerGraveyardCards[2] = {};

	//Set board tiles to empty (will be filled when game is rendered). 
	_playerHandTiles[1] = {};
	_playerHandTiles[2] = {};
	_playerBoardTiles[1] = {};
	_playerBoardTiles[2] = {};
	_playerGraveyardTiles[1] = {};
	_playerGraveyardTiles[2] = {};
	_playerTargetTiles[1] = Tile();
	_playerTargetTiles[2] = Tile();
	
	//Attempt to load spritesheet and throw error if fails.
	std::string sprite_path = std::string(RESOURCE_DIR) + "/img/sprite_sheet.png";
	std::cout << "Loading spritesheet from: " << sprite_path << std::endl;

	if (!GameParameters::spritesheet.loadFromFile(sprite_path)) {
		std::cerr << "Failed to load spritesheet!" << std::endl;
	}

	//Attempt to load font and throw error if fails.
	std::string font_path = std::string(RESOURCE_DIR) + "/txt/PublicPixel.otf";
	std::cout << "Loading font from: " << font_path << std::endl;

	if (!GameParameters::font.loadFromFile(font_path)) {
		std::cerr << "Failed to load font!" << std::endl;
	}

	//Cut cardDescBar from spritesheet
	sf::Sprite temp(GameParameters::spritesheet);
	temp.setTextureRect(
		sf::IntRect(
			sf::Vector2i(429, 90),
			sf::Vector2i(16, 45)));
	GameParameters::cardDescBar = temp;

	temp.setTextureRect(
		sf::IntRect(
			sf::Vector2i(429, 135),
			sf::Vector2i(16, 45)));
	GameParameters::cardEnergyBar = temp;

	//Cut club icon from spritesheet
	temp.setTextureRect(sf::IntRect(
		sf::Vector2i(445, 90),
		sf::Vector2i(4, 4)));
	GameParameters::club = temp;

	//Cut heart icon from spritesheet
	temp.setTextureRect(sf::IntRect(
		sf::Vector2i(445, 94),
		sf::Vector2i(4, 4)));
	GameParameters::heart = temp;

	sf::RectangleShape endTurnButton;
	endTurnButton.setPosition(Board::gridToPixels(16, 5));
	endTurnButton.setSize(Board::gridToPixels(2, 1));
	endTurnButton.setFillColor(sf::Color::Red);
	GameParameters::p1EndTurnButton = endTurnButton;

	sf::Text endTurnText;
	endTurnText.setCharacterSize(8);
	endTurnText.setFont(GameParameters::font);
	endTurnText.setColor(sf::Color::Black);
	endTurnText.setString("End Turn");
	endTurnText.setPosition(sf::Vector2f(1090, 480));

	GameParameters::p1EndTurnText = endTurnText;

	endTurnText.setPosition(sf::Vector2f(1090, 120));
	GameParameters::p2EndTurnText = endTurnText;

	endTurnButton.setPosition(Board::gridToPixels(16, 1));
	GameParameters::p2EndTurnButton = endTurnButton;

	endTurnText.setPosition(sf::Vector2f(1335, 120));
	endTurnText.setString("Return to Menu");
	GameParameters::returnToMenuText = endTurnText;

	endTurnButton.setPosition(Board::gridToPixels(20, 1));
	endTurnButton.setFillColor(sf::Color::Green);
	GameParameters::returnToMenuButton = endTurnButton;

	/*
    bool draggingCard = false;
    
    while (window.isOpen()) {

        bool allowedToMove = true;

        // Interactable tiles (using mouse...)
         // window should recognise where mouse is
        sf::Vector2i mousePos = sf::Mouse::getPosition(window);

        // breakpoint to check mouse position
        // Continously calculates as prog runs (good)
        int currentTileX = mousePos.x / Board::tileWidth;
        int currentTileY = mousePos.y / Board::tileHeight;

        // highlights (reactive)
        // do not work in fs, only minimised / default window
        sf::RectangleShape highlightTile(sf::Vector2f(Board::tileWidth, Board::tileHeight));

        highlightTile.setPosition(currentTileX * Board::tileWidth, currentTileY * Board::tileHeight);
        highlightTile.setFillColor(sf::Color(255, 255, 0, 100)); // Yellow with transparency  
        window.draw(highlightTile);

        sf::Event event;

        while (window.pollEvent(event)) {

            if (event.type == sf::Event::Closed) {
                window.close();
            }

            // disable movement for now 
            
            // Mouse drags card
			if (event.type == sf::Event::MouseButtonPressed) {

				if (event.mouseButton.button == sf::Mouse::Left) {

                    // test statement
                    std::cout << "MOUSE INTERACT\n";

					// Get mouse position
					sf::Vector2i mousePos = sf::Mouse::getPosition(window);
					// Convert to grid coordinates
                    // Print out grid positions (test passed)
					sf::Vector2f gridPos = pixelsToGrid(sf::Vector2f(mousePos));
					std::cout << "Mouse pressed at grid position: (" << gridPos.x << ", " << gridPos.y << ")" << std::endl;

                    // Prepare for future logic with allowed to move var
                    if (cardTest1.getGlobalBounds().contains(
                        static_cast<float>(mousePos.x),
                        static_cast<float>(mousePos.y))
                        && allowedToMove == true) {
                        draggingCard = true;
                    }

				}
			}

            // Mouse releases card
            if (event.type == sf::Event::MouseButtonReleased) {
                if (event.mouseButton.button == sf::Mouse::Left) {

                    std::cout << "MOUSE RELEASE\n";

                    sf::Vector2i mousePos = sf::Mouse::getPosition(window);
                    sf::Vector2f gridPos = pixelsToGrid(sf::Vector2f(mousePos));
                    std::cout << "Mouse released at grid position: (" << gridPos.x << ", " << gridPos.y << ")" << std::endl;

                    // Only move it if the tile it was on was interacted with ?
                    if (draggingCard == true) {
                        cardTest1.setPosition(gridPos.x * Board::tileWidth, gridPos.y * Board::tileHeight);
                    }

                    // reset to default val
                    draggingCard = false;
                }
            }
            
        }

        //window.draw(cardTest1);
        window.display();
		        
    }
	*/
}

void Board::removeDeadCards() {

	//Loop through both players.
	for (int i = 0; i < _playerBoardCards.size(); i++) {

		//Number of dead cards recorded for this player (must adjust indexes to account for this).
		int deadCount = 0;

		//Loop through all of the players board cards.
		for (int j = 0; j < _playerBoardCards[i].size(); j++) {
			//If the currently iterated card is dead.
			if (_playerBoardCards[i][j - deadCount].getIsDead()) {
				//If the card was captured (by ace of clubs) remove capture and unset the ace's capture.
				if (_playerBoardCards[i][j - deadCount].getCaptured()) {
					_playerCapturedCard[i == 1 ? 2 : 1].setCardRank(0);
					_playerBoardCards[i][j - deadCount].setCaptured(false);
				}
				//If the card was the ace of clubs, free the card it had captured.
				if (_playerCapturedCard[i].getCardRank() != 0 &&
					_playerBoardCards[i][j - deadCount].getCardRank() == 1 &&
					_playerBoardCards[i][j - deadCount].getCardSuit().getSuitName() == clubs) {
					_playerCapturedCard[i].setCardRank(0);

					for (int k = 0; k < _playerBoardCards[i == 1 ? 2 : 1].size(); k++) {
						if (_playerBoardCards[i == 1 ? 2 : 1][k].getCaptured()) {
							_playerBoardCards[i == 1 ? 2 : 1][k].setCaptured(false);
							break;
						}
					}
				}
				// Add to the graveyard
				pushToFrontOfGraveyard(i, _playerBoardCards[i][j - deadCount]);

				//If card is dead erase it from the list.
				_playerBoardCards[i].erase(_playerBoardCards[i].begin() + j - deadCount);
				//Increment removed cards.
				deadCount++;
			}
		}
	}
}

bool Board::playCard(Player* player, Player* opponent, Card& card) {
	//Don't let the card be played if the player doesn't have enough energy.
	if (player->getCurrentEnergy() < card.getCardEnergyCost()) {
		return false;
	}

	//Cards that are played to the board before being used.
	if (card.getCardSuit().getSuitName() == clubs || card.getCardSuit().getSuitName() == hearts) {
		//Determine which board to apply cards to.
		std::vector<Card>* cards = &_playerBoardCards[player->getPlayerNumber()];

		//Check if board size is less than limit.
		if (cards->size() < GameParameters::boardSize) {
			//Card shouldn't be usable until next turn.
			card.setIsUsable(false);
			//Add card to board.
			cards->push_back(card);
			//Reduce player energy by card cost.
			player->setCurrentEnergy(player->getCurrentEnergy() - card.getCardEnergyCost());
			//Remove card from hand.
			player->removeHandCard(card);

			//Card played successfully.
			return true;
		}
	}

	// Otherwise card was not played.
	return false;
}

bool Board::playCard(Player* player, Player* opponent, Card& card, Card& target) {
	//Don't let the card be played if the player doesn't have enough energy.
	if (player->getCurrentEnergy() < card.getCardEnergyCost()) {
		return false;
	}

	// Cards that are played straight from the hand.
	if (card.getCardSuit().getSuitName() == diamonds || card.getCardSuit().getSuitName() == spades) {
		// Try to play the card.
		if (playCardRankAndSuit(player, opponent, card, target)) {
			//If succeeds remove card from hand and reduce player energy by card cost.
			player->setCurrentEnergy(player->getCurrentEnergy() - card.getCardEnergyCost());

			// Then add to graveyard
			pushToFrontOfGraveyard(player, card);

			player->removeHandCard(card);
			
			// Card played successfully.
			return true;
		}
	}

	// Otherwise card was not played.
	return false;
}

std::vector<Card>& Board::getEnemyCards(Player* player) {
	//Make sure all dead cards are removed before getting cards.
	removeDeadCards();

	//Return player 2's cards if player 1 and vice versa.
	return _playerBoardCards[player->getEnemyPlayerNumber()];
}

bool Board::effectEnemyKingOfHearts(Player* player, Effect effect) {
	//Make sure all dead cards are removed before getting cards.
	removeDeadCards();

	//Try get enemy king of hearts.
	Card* king = getEnemyKingOfHearts(player);

	//If king doesn't exist return false.
	if (king == nullptr) {
		return false;
	}

	//Otherwise apply effect to king.
	return effect.applyEffect(king);
}

std::vector<Card>& Board::getFriendlyCards(Player* player) {
	//Make sure all dead cards are removed before getting cards.
	removeDeadCards();

	return _playerBoardCards[player->getPlayerNumber()];
}

std::vector<Card>& Board::getFriendlyGraveyardCards(Player* player) {
	//Make sure all dead cards are removed before getting cards.
	removeDeadCards();

	return _playerGraveyardCards[player->getPlayerNumber()];
}

void Board::pushToFrontOfGraveyard(Player* player, Card card) {

	auto cards = &getFriendlyGraveyardCards(player);

	pushFrontGraveyard(cards, card);
}

void Board::pushToFrontOfGraveyard(int pNum, Card card) {

	auto cards = &_playerGraveyardCards[pNum];

	pushFrontGraveyard(cards, card);
}

void Board::turnCardsInto11Aces(std::map<int, std::vector<Card>> map) {

	//Loop through both players.
	for (int i = 0; i < map.size(); i++) {
		//Loop through all player board cards.
		for (int j = 0; j < map[i].size(); j++) {
			if (map[i][j].getCardRank() == 1) {
				map[i][j].setCardEnergyCost(11);

				//New max health should be 22 if a club, and 11 if a heart.
				int newMaxHealth = (map[i][j].getCardSuit().getSuitName() == clubs ? 22 : 11);

				//New current health should be the new max health minus the current missing health (max - current).
				map[i][j].setCardHealth(newMaxHealth -
					(map[i][j].getCardMaxHealth() - map[i][j].getCardHealth()));

				//Set new max health.
				map[i][j].setMaxHealth(newMaxHealth);
			}
		}
	}
}

void Board::pushFrontGraveyard(std::vector<Card>* cards, Card card)
{
	cards->push_back(card);

	for (int i = cards->size() - 1; i > 0; i--) {
		cards->at(i) = cards->at(i - 1);
	}

	cards->at(0) = card;
}

void Board::turnBoardCardsInto11Aces()
{
	turnCardsInto11Aces(_playerBoardCards);
}

void Board::turnGraveyardCardsInto11Aces()
{
	turnCardsInto11Aces(_playerGraveyardCards);
}

bool Board::getIsEnemyAttackable(Player* player) {
	//Set flag to true by default.
	bool attackable = true;

	for (Card card : _playerBoardCards[player->getEnemyPlayerNumber()]) {
		if (card.getCardSuit().getSuitName() == clubs) {
			//If found a club, set flag to false.
			attackable = false;
			//End loop.
			break;
		}
	}

	//Return flag.
	return attackable;
}

bool Board::getCardHasTarget(Player* player, Card* card)
{
	//Card cannot be played if they don't have enough energy.
	if (player->getCurrentEnergy() < card->getCardEnergyCost()) {
		return false;
	}

	//Cards that are played to the board before being used.
	if (getCardCanBePlayedOnBoard(card)) {
		std::vector<Card>* cards;

		cards = &getFriendlyCards(player);

		//Check if board size is less than limit.
		if (cards->size() < GameParameters::boardSize) {
			//If so there is space to play it.
			return true;
		}
	}

	// Cards that are played straight from the hand.
	else {
		std::vector<Card>* cards;

		//Get friendly cards if diamond, enemy cards if spades
		cards = (card->getCardSuit().getSuitName() == diamonds ? &getFriendlyCards(player) : &getEnemyCards(player));

		//Check if there is any card to apply to
		if (cards->size() > 0) {
			return true;
		}
	}

	return false;
}

bool Board::getCardHasTargetNoEnergyReq(Player* player, Card* card)
{
	std::vector<Card>* cards;

	//Get friendly cards if diamond, enemy cards if spades
	cards = (card->getCardSuit().getSuitName() == hearts ? &getFriendlyCards(player) : &getEnemyCards(player));

	if (cards->size() > 0) {
		return true;
	}
}

bool Board::getCardCanBePlayedOnBoard(Card* card)
{
	if(card->getCardSuit().getSuitName() == clubs || card->getCardSuit().getSuitName() == hearts){
		return true;
	}

	return false;
}

bool Board::playCardRankAndSuit(Player* player, Player* opponent, Card& card, Card& target) {
	switch (card.getCardRank()) {
		// Ace
		case 1:
			// Check turn-number/current energy
			// Special if 11 ace
			if (GameSystem::getMaxEnergy() >= 11) {

				Effect effect;

				switch (card.getCardSuit().getSuitName()) {
				case hearts:
					// effect handled elsewhere
					//tryPlayCardToEffectable(player, opponent, card);
					// 11 Ace - Heal all friendly minions by 5 every turn while on the board.
					card.setIsUsable(false);
					return applyAceHeartsEffect(player);
					break;
				case clubs:
					/*
					11 Ace - Captures an enemy minion. The captured cannot do any action, and takes 11 damage every turn until they die. 
					Can only be freed by cleanse or capturing/killing. Once the captured card dies, the ace can capture another card. 
					The captured does not start taking damage until the turn after the capture.
					*/
					//tryPlayCardToEffectable(player, opponent, card);
					if (target.getCardRank() == 0) {
						return false;
					}

					if (!getPlayersAceOfClubsHasCapturedCard(player)) {
						card.setIsUsable(false);

						return tryPlayCardToEffectable(player, opponent, card, target);
					}
					break;
				case spades:
					// 11 Ace - Instakills anything it is applied to.
					effect = Effect(false, damage, 2000.f);
					card.setEffect(effect);

					return tryPlayCardToEffectable(player, opponent, card, target);
					break;
				case diamonds:
					// 11 Ace - Fully restore energy plus gain an extra 11.
					/// playCard subtracts this card's own cost afterwards, so add it back here,
					/// otherwise the +11 bonus is cancelled out.
					player->setCurrentEnergy(GameSystem::getMaxEnergy() + 11 + card.getCardEnergyCost());
					return true;
					break;
				default:
					break;
				}

			}
			
			else {
				if (target.getCardRank() == 0) {
					return tryPlayCardToEffectable(player, opponent, card);
				}

				return tryPlayCardToEffectable(player, opponent, card, target);
			}

			break;
		// Jack
		case 11:
			switch (card.getCardSuit().getSuitName()) {
				case hearts:
					// effect handled elsewhere
					if (target.getCardRank() == 0) {
						return tryPlayCardToEffectable(player, opponent, card);
					}

					// Return whether the cleanse worked, so the board redraws straight away.
					return tryPlayCardToEffectable(player, opponent, card, target);
					break;
				case clubs:
					// damage between 5 and 20
					if (target.getCardRank() == 0) {
						return tryPlayCardToEffectable(player, opponent, card);
					}

					{
						bool used = tryPlayCardToEffectable(player, opponent, card, target);
						// Roll new random damage for the Jack's next attack.
						card.generateJackDamage();
						// Return whether the attack worked, so the board redraws straight away.
						return used;
					}
					break;
				case spades:
					// Jack - Doubles mana cost of all cards in the opponent’s hand (to a cap of their max mana).
					return jackSpadeEffectable(opponent);
					break;
				case diamonds:
					{
						// Halving applies to the whole hand, including this Jack, which is still in it,
						// so remember its cost and restore it before playCard charges it.
						int jackCost = card.getCardEnergyCost();
						bool applied = jackDiamondEffectable(player);
						card.setCardEnergyCost(jackCost);
						return applied;
					}
					break;
				default:
					break;
				}

			break;

		// Queen
		case 12:

			switch (card.getCardSuit().getSuitName()) {
				case hearts:
					// Graveyard
					// Bring back the next numbered card from the graveyard once every 3 turns 
					if (applyQueenHeartsEffect(player)) {
						card.setIsUsable(false);
						return true;
					}

					else {
						std::cout << "\nERROR: No card in graveyard.\n\n";
						return false;
					}

					break;
					// hearts elsewhere
				case clubs:
					// Damage dealt is spread evenly across all enemy minions.
					if (applyQueenClubsEffect(player)) {
						card.setIsUsable(false);
						return true;
					}
					break;
				case spades:
					// Halves all enemy damage dealt for 2 turns.
					return applyQueenSpadeEffect(player);
					break;
				case diamonds:
					// Bring back one non-ace from graveyard (then Queen disappears).
					if (applyQueenDiamondEffect(player)) {
						return true;
					}
					else {
						std::cout << "\nERROR: No card in graveyard.\n\n";
						return false;
					}
					break;
				default:
					break;
			}

			break;

		// King
		case 13:

			// Suits
			switch (card.getCardSuit().getSuitName()) {
				// Cannot heal or be healed. All damage dealt to any friendly card is dealt to this card instead. Has 100 health.
				case hearts:
					// When an attack is made, just check if its on the board
					//kingHeartsEffectable(player);
					card.setIsUsable(false);
					break;
				case clubs:
					// King - Has 40 health instead of 20. Deals 5 damage instead of 10.
					// Should be in card / hardcoded
					if (target.getCardRank() == 0) {
						return tryPlayCardToEffectable(player, opponent, card);
					}

					return tryPlayCardToEffectable(player, opponent, card, target);
					break;
				case spades:
					// King - Skips the opponent’s next turn.
					// NON FUNCTIONAL
					return applyKingSpadeEffect(player);
					break;
				case diamonds:
					// King - Rally effect. Grant all cards on board 10 overhealth.
					if (applyKingDiamondEffect(player)) {
						return true;
					}
					else {
						std::cout << "\nERROR: No cards to apply overhealth.\n\n";
						return false;
					}
					break;
				default:
					break;
			}

			break;

			//IF NORMAL CARD
		default:
			if (target.getCardRank() == 0) {
				return tryPlayCardToEffectable(player, opponent, card);
			}

			return tryPlayCardToEffectable(player, opponent, card, target);
			break;
		}
	
	return false;
}

bool Board::tryPlayCardToEffectable(Player* player, Player* opponent, Card& card, Card& target) {
	
	std::vector<Card>* cardsToApplyTo;
	Player* playerToApplyTo;
	int index = 1;
	bool kingOfHeartsPresentOnEnemyBoard = false;

	// Apply card to enemy.
	if (card.getCardSuit().getSuitName() == clubs || card.getCardSuit().getSuitName() == spades) {

		kingOfHeartsPresentOnEnemyBoard = getEnemyHasKingOfHeartsOnBoard(opponent);

		if (kingOfHeartsPresentOnEnemyBoard) {
			if (card.getCardRank() == 1 && card.getCardSuit().getSuitName() == clubs && GameSystem::getMaxEnergy() >= 11) {
				applyAceOfClubsEffect(player, getEnemyKingOfHearts(opponent));
			}
			else if (effectEnemyKingOfHearts(player, card.getCardEffect())) {
			}
			else {
				return false;
			}

			card.setIsUsable(false);
			return true;
		}

		else {
			cardsToApplyTo = &getEnemyCards(player);
		}

		playerToApplyTo = opponent;
	}

	// Apply card to ally.
	else {
		cardsToApplyTo = &getFriendlyCards(player);
		playerToApplyTo = player;
	}

	if (target.getCardRank() == 0 && (card.getCardSuit().getSuitName() == hearts || card.getCardSuit().getSuitName() == clubs)) {

		if ((card.getCardSuit().getSuitName() == clubs && getIsEnemyAttackable(player) || (card.getCardSuit().getSuitName() == hearts))) {
			return card.applyCardEffect(playerToApplyTo);
		}
		else {
			return false;
		}
	}

	// Make sure card exists as in the target cards.
	for (int i = 0; i < cardsToApplyTo->size(); i++) {
		// If card does exist, play the card.
		if (&cardsToApplyTo->at(i) == &target) {
			// If card is an ace of clubs do the capturing stuff.
			if (card.getCardRank() == 1 && card.getCardSuit().getSuitName() == clubs && GameSystem::getMaxEnergy() >= 11) {
				return applyAceOfClubsEffect(player, &target);
			}

			//Attempt to apply effect.
			return card.applyCardEffect(&target);
		}
	}

	return false;
}

bool Board::jackSpadeEffectable(Player* opponent) {

	opponent->doubleHandEnergyCost();

	return true;
}

bool Board::jackDiamondEffectable(Player* player) {

	return player->halfHandEnergyCost();
}

void Board::resetDamageDebuffs(Player* player)
{
	std::vector<Card>* cardsToReset = &_playerBoardCards[player->getPlayerNumber()];

	for (int i = 0; i < cardsToReset->size(); i++) {
		cardsToReset->at(i).resetDamageDecrease();
	}
}

bool Board::applyQueenHeartsEffect(Player* player) {

	return graveyardTemplate(player, 1);

	//return true;
	
}

bool Board::graveyardTemplate(Player* player, int num) {

	//Allow player to choose card / player to apply effect to.
	bool validating = true;


	std::vector<Card>* cardsToApplyTo = &getFriendlyGraveyardCards(player);

	if (cardsToApplyTo->size() == 0) {
		return false;
	}

	// 1 for hearts, 2 for diamonds

	while (validating) {

		//Breaks out if no cards to revive
		if (cardsToApplyTo->size() == 0) {
			return true;
		}

		//Prints out a list of numebered cards that could be revived
		std::cout << "Select card to revive:\n";

		int limit = 1;

		for (int i = 0; i < cardsToApplyTo->size(); i++) {
			// numbered only
			if (num == 1) {
				if (cardsToApplyTo->at(i).getCardRank() < 11) {
					std::cout
						<< (i + 1)
						<< ": "
						<< GameParameters::cardNames[cardsToApplyTo->at(i).getCardRank()]
						<< " of "
						<< GameParameters::suitNames[cardsToApplyTo->at(i).getCardSuit().getSuitName()]
						<< std::endl;

					limit++;
				}
			}
			else if (num == 2) {
				if (cardsToApplyTo->at(i).getCardRank() != 1) {
					std::cout
						<< (i + 1)
						<< ": "
						<< GameParameters::cardNames[cardsToApplyTo->at(i).getCardRank()]
						<< " of "
						<< GameParameters::suitNames[cardsToApplyTo->at(i).getCardSuit().getSuitName()]
						<< std::endl;

					limit++;
				}
			}

		}

		int num1;
		std::cin >> num1;
		int index = 0;
		bool doCheck = false;

		//Within bounds of options
		if (num1 < limit && num1 > 0) {
			for (int i = 0; i < player->getDeck().getDrawnCards().size(); i++) {
				doCheck = false;

				if (num == 1 && cardsToApplyTo->at(num1 - 1).getCardRank() < 11) {
					doCheck = true;
				}

				else if (num == 2 && cardsToApplyTo->at(num1 - 1).getCardRank() != 1) {
					doCheck = true;
				}

				if (doCheck) {
					if (player->getDeck().getDrawnCards()[index].getCardRank() == cardsToApplyTo->at(num1 - 1).getCardRank()
						&& player->getDeck().getDrawnCards()[index].getCardSuit().getSuitName() == cardsToApplyTo->at(num1 - 1).getCardSuit().getSuitName()) {
						//Removes Card from drawn cards
						player->getDeck().eraseAt(index);

						//Removes card from graveyard cards.
						cardsToApplyTo->erase(cardsToApplyTo->begin() + num1 - 1);

						validating = false;
						break;
					}

					index++;
				}
			}
		}
	}

	return true;

}

bool Board::applyQueenClubsEffect(Player* player) {

	std::vector<Card>* cardsToApplyTo = &getEnemyCards(player);

	for (int i = 0; i < cardsToApplyTo->size(); i++) {
		// attack each card on the board by 10 / the number of cards on the board
		cardsToApplyTo->at(i).reduceHealth(10 / cardsToApplyTo->size());
	}

	return true;

}

bool Board::applyQueenSpadeEffect(Player* player) {

	std::vector<Card>* cardsToApplyTo = &getFriendlyCards(player);

	for (int i = 0; i < cardsToApplyTo->size(); i++) {
		cardsToApplyTo->at(i).setDamageDecreasePercent(0.5f);
	}

	return true;

}

bool Board::applyQueenDiamondEffect(Player* player) {

	return graveyardTemplate(player, 2);

	// Will it dissapear itself as property of being a diamond or will this manually have to be handled (ie code from effectable?)
}

bool Board::applyKingDiamondEffect(Player* player) {

	std::vector<Card>* cardsToApplyTo = &getFriendlyCards(player);

	if (cardsToApplyTo->size() == 0) {
		return false;
	}

	for (int i = 0; i < cardsToApplyTo->size(); i++) {
		// Give 10 overhealth. Cannot be healed
		// In the situation that the king dies, and is revived whilst cards have overhealth ...
		// Just set back to 10
		cardsToApplyTo->at(i).setOverhealth(10);
	}
	return true;

}

bool Board::applyKingSpadeEffect(Player* player) {
	_system->setSkipTurn(true);
	return true;
}

bool Board::getEnemyHasKingOfHeartsOnBoard(Player* opponent) {
	// potential issue / may require different function in card (?)
	std::vector<Card>* cardsToApplyTo = &getFriendlyCards(opponent);

	return (getEnemyKingOfHearts(opponent) != nullptr);
}

Card* Board::getEnemyKingOfHearts(Player* opponent)
{
	std::vector<Card>* cardsToApplyTo = &getFriendlyCards(opponent);

	for (int i = 0; i < cardsToApplyTo->size(); i++) {
		// Enum?
		if (cardsToApplyTo->at(i).getCardSuit().getSuitName() == hearts && cardsToApplyTo->at(i).getCardRank() == 13) {
			// Then apply the damage to the king of hearts instead. Return true
			return &cardsToApplyTo->at(i);
		}
	}

	return nullptr;
}

bool Board::applyAceHeartsEffect(Player* player) {
	
	std::vector<Card>* cardsToApplyTo = &getFriendlyCards(player);

	// 11 Ace - Heal all friendly minions by 5 every turn while on the board.
	for (int i = 0; i < cardsToApplyTo->size(); i++) {
		Effect heal = Effect(true, healing, 5);
		cardsToApplyTo->at(i).applyEffect(heal);
	}

	return true;

}

bool Board::getPlayersAceOfClubsHasCapturedCard(Player* player)
{
	return (_playerCapturedCard[player->getPlayerNumber()].getCardRank() != 0);
}

bool Board::applyAceOfClubsEffect(Player* player, Card* card)
{
	if (getPlayersAceOfClubsHasCapturedCard(player)) {
		return false;
	}

	if (_playerCapturedCard[player->getEnemyPlayerNumber()].getCardRank() != 0 &&
		card->getCardRank() == 1 &&
		card->getCardSuit().getSuitName() == clubs) {

		std::vector<Card>* cards = &getFriendlyCards(player);

		for (int i = 0; i < cards->size(); i++) {
			cards->at(i).setCaptured(false);
		}
		_playerCapturedCard[player->getEnemyPlayerNumber()].setCardRank(0);
	}

	card->setCaptured(true);

	_playerCapturedCard[player->getPlayerNumber()];

	return true;
}

bool Board::applyAceOfClubsDamage(Player* player)
{
	Effect effect(false, damage, 11.f);

	std::vector<Card>* cards = &getEnemyCards(player);

	if (_playerCapturedCard[player->getPlayerNumber()].getCardRank() != 0) {
		for (int i = 0; i < cards->size(); i++) {
			if (cards->at(i).getCardRank() == _playerCapturedCard[player->getPlayerNumber()].getCardRank() &&
				cards->at(i).getCardSuit().getSuitName() == _playerCapturedCard[player->getPlayerNumber()].getCardSuit().getSuitName()) {
				cards->at(i).applyEffect(effect);
			}
		}
	}
	else {
		return false;
	}

	removeDeadCards();

	return true;
}

void Board::setPlayerCardsUsable(Player* player) {
	std::vector<Card>* cards = &getFriendlyCards(player);

	//Loop through all of player's cards and set them as usable.
	for (int i = 0; i < cards->size(); i++) {
		if (!(cards->at(i).getCardRank() == 13 &&
			cards->at(i).getCardSuit().getSuitName() == hearts) &&
			!(cards->at(i).getCaptured()) &&
			!(cards->at(i).getCardRank() == 1 &&
				cards->at(i).getCardSuit().getSuitName() == clubs &&
				GameSystem::getMaxEnergy() >= 11 &&
				(_playerCapturedCard[player->getPlayerNumber()]).getCardRank() != 0)
			) {
			cards->at(i).setIsUsable(true);
		}
	}
}

sf::Sprite Board::cutCard(Card card) {
	sf::Sprite cardSprite(GameParameters::spritesheet);

	//Cut out card from spritesheet (should work for ranks ace - king).
	cardSprite.setTextureRect(
		sf::IntRect(
			sf::Vector2i(
				(card.getCardRank() - 1) * (GameParameters::tileWidth / 2),
				(card.getCardSuit().getSuitName() - 1) * (GameParameters::tileHeight / 2)),
			sf::Vector2i(
				(GameParameters::tileWidth / 2),
				(GameParameters::tileHeight / 2))));

	//Return cut sprite.
	return cardSprite;
}

void Board::changeTileToOccupied(int xVal, int yVal) {
	/*
	for (x = 0; x < ((int)(GameParameters::windowWidth /
		(GameParameters::tileWidth + GameParameters::cardDescBarWidth))); x++) {
		for (int y = 0; y < GameParameters::windowHeight / GameParameters::tileHeight - 1; y++) {
			if (x == xVal && y = yVal) {

			}
		}
	}
	*/
	for (Tile tile : boardTiles) {
		if (tile.getX() == xVal && tile.getY() == yVal) {
			tile.setOccupied(true);
		}
	}
}

Tile Board::getTileFromBoardtiles(int xVal, int yVal) {
	for (Tile tile : boardTiles) {
		if (tile.getX() == xVal && tile.getY() == yVal) {
			return tile;
		}
	}
}

sf::Sprite Board::setPositionRelativeToCardDescBar(Tile tile, sf::Sprite sprite, int xOffset, int yOffset)
{
	sprite.setPosition((GameParameters::tileWidth + GameParameters::cardDescBarWidth) * tile.getX() + xOffset * 2 + GameParameters::tileWidth,
		GameParameters::tileHeight * tile.getY() + GameParameters::healthBarHeight + yOffset * 2);
	return sprite;
}

sf::Text Board::setPositionRelativeToCardDescBar(Tile tile, sf::Text sprite, int xOffset, int yOffset) {
	sprite.setPosition((GameParameters::tileWidth + GameParameters::cardDescBarWidth) * tile.getX() + xOffset * 2 + GameParameters::tileWidth,
		GameParameters::tileHeight * tile.getY() + GameParameters::healthBarHeight + yOffset * 2);
	return sprite;
}

std::vector<std::map<int, std::vector<Tile>>*> Board::getTileMaps()
{
	return { &_playerHandTiles, &_playerBoardTiles, &_playerGraveyardTiles };
}

std::map<int, Tile> Board::getPlayerTargetTiles()
{
	return _playerTargetTiles;
}

void Board::placeCardsOnBoard(Player* p1, Player* p2, sf::RenderWindow& window) {

	//New system trial code
	// Player 2 healthbar space

	_playerHandTiles[1] = {};
	_playerHandTiles[2] = {};
	_playerBoardTiles[1] = {};
	_playerBoardTiles[2] = {};
	_playerGraveyardTiles[1] = {};
	_playerGraveyardTiles[2] = {};

	Player* p;
	std::vector<int> limits = { 
		GameParameters::handSize, 
		GameParameters::boardSize, 
		8
	};
	std::vector<std::map<int, std::vector<Tile>>*> maps = { 
		&_playerHandTiles, 
		&_playerBoardTiles, 
		&_playerGraveyardTiles 
	};

	for (int i = 0; i < 2; i++) {
		if (i == 0) {
			p = p1;
		}
		else {
			p = p2;
		}

		_playerTargetTiles[i] = Tile(3, (p->getPlayerNumber() == 1 ? 4 : 1), true, GameParameters::tileWidth, GameParameters::tileHeight, sf::Color::Blue);

		std::vector<std::vector<Card>> currentCards = {
			p->getHand(),
			getFriendlyCards(p),
			getFriendlyGraveyardCards(p)
		};

		std::vector<int> xPositions = {
			0,
			1,
			8
		};

		std::vector<int> yPositions = {
			(p->getPlayerNumber() == 1 ? 5 : 0),
			(p->getPlayerNumber() == 1 ? 3 : 2),
			(p->getPlayerNumber() == 1 ? 3 : 2)
		};

		//loop through hand, then board, then graveyard
		for (int k = 0; k < limits.size(); k++) {
			for (int j = 0; j < limits[k]; j++) {
				//always create a tile even if there isnt a card in it
				Tile tile(j + xPositions[k], yPositions[k], true, GameParameters::tileWidth, GameParameters::tileHeight, sf::Color::Yellow);

				sf::Sprite s;
				sf::Text txt;
				txt.setFont(GameParameters::font);
				txt.setCharacterSize(8);

				//otherwise just show the back of the card the represent card of not of the current player
				if (p->getPlayerNumber() != GameParameters::turnNumber && k == 0 && j < currentCards[k].size()) {
					s = sf::Sprite(GameParameters::spritesheet);

					s.setTextureRect(
						sf::IntRect(
							sf::Vector2i(
								(13) * GameParameters::tileWidth / 2,
								(0) * GameParameters::tileHeight / 2),
							sf::Vector2i(
								GameParameters::tileWidth / 2,
								GameParameters::tileHeight / 2)));
					tile.setOccupied(true);
				}

				//cut card if exists
				//only do this if there is a card in that slot
				else if (j < currentCards[k].size()) {
					//cut card
					s = cutCard(currentCards[k][j]);
					tile.setOccupied(true);
					tile.resetCardDescBarSprites();

					if (k == 0) {
						tile.addCardDescBarSprite(setPositionRelativeToCardDescBar(tile, GameParameters::cardEnergyBar, 0, 0));
						txt.setString(std::to_string(currentCards[k][j].getCardEnergyCost()));
						txt.setColor(sf::Color(0, 0, 0, 255));
						tile.addCardDescBarSprite(setPositionRelativeToCardDescBar(tile, txt, 9, 20));
					}

					else if (k == 1) {
						tile.addCardDescBarSprite(setPositionRelativeToCardDescBar(tile, GameParameters::cardDescBar, 0, 0));

						if (currentCards[k][j].getCardSuit().getSuitName() == clubs) {
							//If the card is a club, draw the club icon in the first slot.
							tile.addCardDescBarSprite(setPositionRelativeToCardDescBar(tile, GameParameters::club, 3, 7));

							//Set the colour of the text next to it to the club colour.
							txt.setColor(sf::Color(91, 110, 225, 255));
						}

						else if (currentCards[k][j].getCardSuit().getSuitName() == hearts) {
							//If the card is a heart, draw the heart icon in the first slot.
							tile.addCardDescBarSprite(setPositionRelativeToCardDescBar(tile, GameParameters::heart, 3, 7));

							//Set the colour of the text next to it to the heart colour.
							txt.setColor(sf::Color(255, 0, 0, 255));
						}

						//Set the text to the value of the card's effect and draw it.
						if (currentCards[k][j].getCardRank() == 11 && currentCards[k][j].getCardSuit().getSuitName() == clubs) {
							txt.setString("?");
						}
						else if (currentCards[k][j].getCardRank() == 12 && currentCards[k][j].getCardSuit().getSuitName() == clubs) {
							txt.setString("0");
						}
						else if (currentCards[k][j].getCardSuit().getSuitName() == clubs || currentCards[k][j].getCardSuit().getSuitName() == hearts) {
							txt.setString(std::to_string((int)currentCards[k][j].getCardEffect().getValue()));
						}
						else {
							txt.setString("");
						}

						tile.addCardDescBarSprite(setPositionRelativeToCardDescBar(tile, txt, 9, 7));

						//Set the text to the value of the card's health and draw it.
						txt.setString(std::to_string((int)currentCards[k][j].getCardHealth()));
						txt.setColor(sf::Color(255, 0, 0, 255));
						tile.addCardDescBarSprite(setPositionRelativeToCardDescBar(tile, txt, 9, 15));


						//Set the text to the value of the card's diamond effect and draw it.
						txt.setString(std::to_string((int)currentCards[k][j].getEffectIncreases()));
						txt.setColor(sf::Color(235, 134, 27, 255));
						tile.addCardDescBarSprite(setPositionRelativeToCardDescBar(tile, txt, 9, 24));

						//SHOULD SHOW THE SPADE EFFECT BUT CURRENTLY DOESNT WORK.
						txt.setString(std::to_string((int)(1.f / currentCards[k][j].getDamageDecrease())));
						txt.setColor(sf::Color(0, 0, 0, 255));
						tile.addCardDescBarSprite(setPositionRelativeToCardDescBar(tile, txt, 9, 33));
					}


				}

				else {
					s = sf::Sprite();
				}

				s.setPosition(tile.getX() * (GameParameters::tileWidth + GameParameters::cardDescBarWidth),
					tile.getY() * GameParameters::tileHeight + GameParameters::healthBarHeight);
				

				//apply sprite to tile
				tile.setCardSprite(s);

				//add tile to dictionary
				maps[k]->at(p->getPlayerNumber()).push_back(tile);
			}
		}
	}

	renderBoard(p1, p2, window);

	//1 is player num, 2 is position in hand array
	//_playerHandTiles[1][2];

	//1 is player num, 0 is position on board array
	//_playerBoardTiles[1][0];

}

void Board::renderBoard(Player* p1, Player* p2, sf::RenderWindow& window)
{
	window.clear();

	sf::RectangleShape healthbarPlayer2Red(sf::Vector2f((GameParameters::windowWidth), GameParameters::healthBarHeight));
	// make sure its being positioned correctly
	healthbarPlayer2Red.setPosition(0.f, 0.f);
	healthbarPlayer2Red.setFillColor(sf::Color::Red);
	window.draw(healthbarPlayer2Red);

	// Place a green on top that will decrease in size as player takes damage
	sf::RectangleShape healthbarPlayer2(sf::Vector2f((float)(GameParameters::windowWidth) * (float)p2->getHealth() / (float)GameParameters::maxPlayerHealth, GameParameters::healthBarHeight));
	healthbarPlayer2.setPosition(0.f, 0.f);
	healthbarPlayer2.setFillColor(sf::Color::Green);
	window.draw(healthbarPlayer2);

	//Player 1 healthbar
	sf::RectangleShape healthbarPlayer1Red(sf::Vector2f((GameParameters::windowWidth), GameParameters::healthBarHeight));
	// make sure its being positioned correctly
	healthbarPlayer1Red.setPosition(0.f, (GameParameters::tileHeight * 6) + GameParameters::healthBarHeight);
	healthbarPlayer1Red.setFillColor(sf::Color::Red);
	window.draw(healthbarPlayer1Red);

	// Place a green on top that will decrease in size as player takes damage
	sf::RectangleShape healthbarPlayer1(sf::Vector2f((float)(GameParameters::windowWidth) * (float)p1->getHealth() / (float)GameParameters::maxPlayerHealth, GameParameters::healthBarHeight));
	// To account for lines (1px each)
	healthbarPlayer1.setPosition(0.f, (GameParameters::tileHeight * 6) + GameParameters::healthBarHeight);
	healthbarPlayer1.setFillColor(sf::Color::Green);
	window.draw(healthbarPlayer1);

	// End turn button
	if (GameParameters::turnNumber == 1) {
		GameParameters::p1EndTurnButton.setFillColor(sf::Color::Red);
		GameParameters::p2EndTurnButton.setFillColor(sf::Color(100, 100, 100, 255));
	}
	else {
		GameParameters::p2EndTurnButton.setFillColor(sf::Color::Red);
		GameParameters::p1EndTurnButton.setFillColor(sf::Color(100, 100, 100, 255));
	}

	window.draw(GameParameters::p1EndTurnButton);
	window.draw(GameParameters::p2EndTurnButton);

	window.draw(GameParameters::p1EndTurnText);
	window.draw(GameParameters::p2EndTurnText);

	window.draw(GameParameters::returnToMenuButton);
	window.draw(GameParameters::returnToMenuText);

	// Text on screen to show turn number and energy
	sf::Text turnNumberText;
	turnNumberText.setFont(GameParameters::font);
	turnNumberText.setCharacterSize(12);
	turnNumberText.setString("Turn: " + std::to_string(GameParameters::turnNumber));
	// Just dummy values for now, see how it looks
	turnNumberText.setPosition(Board::gridToPixels(12, 5));
	window.draw(turnNumberText);

	sf::Text energyText;
	energyText.setFont(GameParameters::font);
	energyText.setCharacterSize(12);
	energyText.setString("Energy: " + std::to_string(p1->getCurrentEnergy()));
	// Just dummy values for now, see how it looks
	energyText.setPosition(Board::gridToPixels(12, 6));
	window.draw(energyText);

	energyText.setString("Energy: " + std::to_string(p2->getCurrentEnergy()));
	// Just dummy values for now, see how it looks
	energyText.setPosition(Board::gridToPixels(12, 1));
	window.draw(energyText);

	auto maps = getTileMaps();

	Tile* dragged = nullptr;

	for (int i = 0; i < maps.size(); i++) {
		for (int j = 0; j < 2; j++) {
			for (int k = 0; k < maps.at(i)->at(j + 1).size(); k++) {

				window.draw(maps.at(i)->at(j + 1).at(k).getShape());

				maps.at(i)->at(j + 1).at(k).getCardSpriteRef()->setScale(sf::Vector2f(2, 2));

				if (maps.at(i)->at(j + 1).at(k).getBeingDragged()) {
					dragged = &maps.at(i)->at(j + 1).at(k);
				}
				else {
					window.draw(maps.at(i)->at(j + 1).at(k).getCardSpriteVal());
				}

				maps.at(i)->at(j + 1).at(k).drawCardDescBarSprite(window);
			}
		}
	}

	for (int i = 0; i < 2; i++) {
		window.draw(_playerTargetTiles[i].getShape());
	}

	if (dragged != nullptr) {
		sf::Sprite s = dragged->getCardSpriteVal();
		//Middle of the card will be where the mouse is until released
		s.setPosition(sf::Mouse::getPosition(window).x / GameSystem::getSizeDifference()["x"] - (GameParameters::tileWidth / 2), sf::Mouse::getPosition(window).y / GameSystem::getSizeDifference()["y"] - (GameParameters::tileHeight / 2));

		dragged->setCardSprite(s);
		window.draw(dragged->getCardSpriteVal());
	}
}