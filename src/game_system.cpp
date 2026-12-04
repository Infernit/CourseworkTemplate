#include "game_system.h"
#include "player.h"
#include "game_parameters.h"
#include "board.h"

#include <iostream>
#include <memory>
#include <vector>

const float AI_MOVE_DELAY = 0.6f;

//________________________________//
//          CONSTRUCTORS          //
//________________________________//
GameSystem::GameSystem() = default;
GameSystem::~GameSystem() = default;

//_______________________________//
//          EVENT HOOKS          //
//_______________________________//
// Event hook. Listens to "PlayerKilled" and runs "playerKilledHandler" when the event is invoked.
void GameSystem::hookPlayerKilled(Player* player) {
	__hook(&Player::PlayerKilled, player, &GameSystem::playerKilledHandler);
}

// Event unhook. Stops listening to "PlayerKilled".
void GameSystem::unhookPlayerKilled(Player* player) {
	__unhook(&Player::PlayerKilled, player, &GameSystem::playerKilledHandler);
}

//___________________________//
//          METHODS          //
//___________________________//
// Runs on game initialisation
void GameSystem::init() {
	GameSystem::createPlayers(_vsAI);

	_maxEnergy = GameParameters::startingEnergy;
	_player1.get()->setCurrentEnergy(_maxEnergy);
	_player2.get()->setCurrentEnergy(_maxEnergy);

	_player1.get()->fillHand();
	_player2.get()->fillHand();

	_board = std::make_unique<Board>(this);

	_turn = 1;
	_skipNextTurn = false;

	_draggingCard = false;
	_cardBeingDragged = nullptr;
	_cardDraggedFrom = nullptr;
	_aiTurnInProgress = false;
	_ai = AIPlayer();
}

// Instantiates player1 & player2
void GameSystem::createPlayers(bool isP2Ai) {
	_player1 = std::make_unique<Player>(false, *this);
	_player2 = std::make_unique<Player>(isP2Ai, *this);
}

void GameSystem::clean()
{
	//Stuff to run when the game is exited.
}

void GameSystem::update(const float& dt, sf::RenderWindow& window)
{
	sf::Vector2i mousePos = sf::Mouse::getPosition(window);
	mousePos.x /= _sizeDifference["x"];
	mousePos.y /= _sizeDifference["y"];

	// If it's the AI's turn, it makes one move at a time with a short pause between each.
	if (_turn == 2 && _player2.get()->getIsAI()) {
		// Start the timer fresh when the AI's turn begins.
		if (!_aiTurnInProgress) {
			_aiTurnInProgress = true;
			_aiMoveClock.restart();
		}

		if (_aiMoveClock.getElapsedTime().asSeconds() >= AI_MOVE_DELAY) {
			_aiMoveClock.restart();

			bool movedThisTime = _ai.makeOneMove(_player2.get(), _player1.get(), _board.get());

			// Nothing left worth doing, so end the AI's turn.
			if (!movedThisTime) {
				_aiTurnInProgress = false;
				nextTurn();
			}

			render(window, game);
			window.display();
		}

		// Keep the window responsive, but ignore clicks during the AI's turn.
		sf::Event event;
		while (window.pollEvent(event)) {
			if (event.type == sf::Event::Closed) {
				window.close();
			}
			if (event.type == sf::Event::Resized) {
				_sizeDifference["x"] = (float)window.getSize().x / (float)GameParameters::windowWidth;
				_sizeDifference["y"] = (float)window.getSize().y / (float)GameParameters::windowHeight;
			}
		}

		return;
	}

	if (_draggingCard) {
		_board.get()->renderBoard(_player1.get(), _player2.get(), window);
		window.display();
	}

	sf::Event event;

	while (window.pollEvent(event)) {

		if (event.type == sf::Event::Closed) {
			window.close();
		}

		if (event.type == sf::Event::Resized) {
			//try and figure out stuff in here

			_sizeDifference["x"] = (float)window.getSize().x / (float)GameParameters::windowWidth;

			_sizeDifference["y"] = (float)window.getSize().y / (float)GameParameters::windowHeight;

			render(window, game);
			window.display();
		}

		if (event.type == sf::Event::MouseButtonPressed) {

			if (event.mouseButton.button == sf::Mouse::Left) {

				if (GameParameters::p1EndTurnButton.getGlobalBounds().contains(
					static_cast<float>(mousePos.x),
					static_cast<float>(mousePos.y))) {

					if (_turn == 1) {
						nextTurn();
						render(window, game);
						window.display();
					}

					continue;
				}

				else if (GameParameters::p2EndTurnButton.getGlobalBounds().contains(
					static_cast<float>(mousePos.x),
					static_cast<float>(mousePos.y))) {

					if (_turn == 2) {
						nextTurn();
						render(window, game);
						window.display();
					}

					continue;
				}

				else if (GameParameters::returnToMenuButton.getGlobalBounds().contains(
					static_cast<float>(mousePos.x),
					static_cast<float>(mousePos.y))) {

					_gameOver = true;

					continue;
				}



				// Get tile the mouse clicked on. Prep for dragging.
				std::vector<std::map<int, std::vector<Tile>>*> mapsToCheck = _board.get()->getTileMaps();

				for (int i = 0; i < mapsToCheck.size(); i++) {
					for (int j = 1; j < 3; j++) {
						for (int k = 0; k < mapsToCheck[i]->at(j).size(); k++) {
							if (mapsToCheck[i]->at(j)[k].getShape().getGlobalBounds().contains(
								static_cast<float>(mousePos.x),
								static_cast<float>(mousePos.y))) {

								if (_turn != j) {
									break;
								}

								switch (i) {
								case 0:
									_cardDraggedFrom = &(j == 1 ?
										_player1.get()->getHandRef() :
										_player2.get()->getHandRef());

									// Make sure the element at index k exists
									if (_cardDraggedFrom->size() > k) {
										// Don't let the player drag cards that can't be used
										if (_board.get()->getCardHasTarget(
											(j == 1 ? _player1.get() : _player2.get()),
											&_cardDraggedFrom->at(k))) {
											_cardBeingDragged = &_cardDraggedFrom->at(k);
										}
									}

									break;
								case 1:
									_cardDraggedFrom = &(j == 1 ?
										_board.get()->getFriendlyCards(_player1.get()) :
										_board.get()->getFriendlyCards(_player2.get()));

									// Make sure the element at index k exists
									if (_cardDraggedFrom->size() > k) {
										// Don't let the player drag cards that can't be used
										if (_cardDraggedFrom->at(k).getIsUsable()) {
											_cardBeingDragged = &_cardDraggedFrom->at(k);
										}
									}
									break;
								case 2:
									_cardDraggedFrom = &(j == 1 ?
										_board.get()->getFriendlyGraveyardCards(_player1.get()) :
										_board.get()->getFriendlyGraveyardCards(_player2.get()));

									if (_cardDraggedFrom->size() > k) {
										//just don't allow this for now
										//_cardBeingDragged = &_cardDraggedFrom->at(k);
									}
									break;
								}

								if (_cardBeingDragged != nullptr) {
									_draggingCard = true;
									_cardSpriteBeingDragged = mapsToCheck[i]->at(j)[k].getCardSpriteRef();
									_tileBeingDragged = &mapsToCheck[i]->at(j)[k];
									mapsToCheck[i]->at(j)[k].setBeingDragged(true);
								}

								break;
							}
						}
					}
				}

			}
		}

		if (event.type == sf::Event::MouseButtonReleased) {

			if (event.mouseButton.button == sf::Mouse::Left) {

				// Put card back where it came from (just default for now)
				if (_cardBeingDragged != nullptr) {
					_tileBeingDragged->setBeingDragged(false);
					_cardSpriteBeingDragged->setPosition(
						_tileBeingDragged->getX() * (GameParameters::tileWidth + GameParameters::cardDescBarWidth),
						_tileBeingDragged->getY() * GameParameters::tileHeight + GameParameters::healthBarHeight);
					_board.get()->renderBoard(_player1.get(), _player2.get(), window);
					window.display();
				}

				for (int i = 0; i < 2; i++) {
					if (_board.get()->getPlayerTargetTiles()[i].getShape().getGlobalBounds().contains(
						static_cast<float>(mousePos.x),
						static_cast<float>(mousePos.y)) && _draggingCard) {
						//try apply the card to the player

						if (_board.get()->playCardRankAndSuit(
							i == 1 ? _player1.get() : _player2.get(),
							i == 1 ? _player2.get() : _player1.get(),
							*_cardBeingDragged)) {

							render(window, game);
							window.display();
						}
					}
				}

				std::vector<std::map<int, std::vector<Tile>>*> mapsToCheck = _board.get()->getTileMaps();

				for (int i = 0; i < mapsToCheck.size(); i++) {
					for (int j = 1; j < 3; j++) {
						for (int k = 0; k < mapsToCheck[i]->at(j).size(); k++) {
							if (mapsToCheck[i]->at(j)[k].getShape().getGlobalBounds().contains(
								static_cast<float>(mousePos.x),
								static_cast<float>(mousePos.y)) && _draggingCard) {

								for (int p = 1; p < 3; p++) {

									Player* player;
									Player* opponent;

									if (p == 1) {
										player = _player1.get();
										opponent = _player2.get();
									}
									else {
										player = _player2.get();
										opponent = _player1.get();
									}

									//Card was dragged from hand.
									if (_cardDraggedFrom == &player->getHandRef()) {
										//Translates to player board. Make sure it's a heart or club.
										if (i == 1 && j == p && _board.get()->getCardCanBePlayedOnBoard(_cardBeingDragged)) {
											if (_board.get()->playCard(player, opponent, *_cardBeingDragged)) {
												render(window, game);
												window.display();
											}
										}
										//Translates to player board. (For diamonds).
										else if (i == 1 && j == p && _board.get()->getCardHasTarget(player, _cardBeingDragged)) {
											//Tries to play card to the card the dragged card is held over.
											if (k >= _board.get()->getFriendlyCards(player).size()) {
												break;
											}

											if (_board.get()->playCard(
												player,
												opponent,
												*_cardBeingDragged,
												_board.get()->getFriendlyCards(player)[k])) {

												render(window, game);
												window.display();
											}
										}
										//Translates to opponent board. (For spades).
										else if (i == 1 && (p == 1 ? j == 2 : j == 1) && _board.get()->getCardHasTarget(player, _cardBeingDragged)) {
											//Tries to play card to the card the dragged card is held over.
											if (k >= _board.get()->getEnemyCards(player).size()) {
												break;
											}

											if (_board.get()->playCard(
												player,
												opponent,
												*_cardBeingDragged,
												_board.get()->getEnemyCards(player)[k])) {

												render(window, game);
												window.display();
											}
										}
									}
									//Card was dragged from board.
									else if (_cardDraggedFrom == &_board.get()->getFriendlyCards(player)) {
										//Translates to player board.
										if (i == 1 && j == p && _board.get()->getCardHasTargetNoEnergyReq(player, _cardBeingDragged)) {
											//Tries to play card to the card the dragged card is held over.
											if (k >= _board.get()->getFriendlyCards(player).size()) {
												break;
											}

											if (_board.get()->playCardRankAndSuit(
												player,
												opponent,
												*_cardBeingDragged,
												_board.get()->getFriendlyCards(player)[k])) {

												render(window, game);
												window.display();
											}
										}
										//Translates to opponent board.
										if (i == 1 && (p == 1 ? j == 2 : j == 1) && _board.get()->getCardHasTargetNoEnergyReq(player, _cardBeingDragged)) {
											if (k >= _board.get()->getEnemyCards(player).size()) {
												break;
											}

											if (_board.get()->playCardRankAndSuit(
												player,
												opponent,
												*_cardBeingDragged,
												_board.get()->getEnemyCards(player)[k])) {

												render(window, game);
												window.display();
											}
										}
									}
								}

								break;
							}
						}
					}
				}

				_draggingCard = false;
				_cardBeingDragged = nullptr;
				_cardDraggedFrom = nullptr;

				/*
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
				*/
			}
		}
	}
}

void GameSystem::render(sf::RenderWindow& window, gameState state)
{
	if (state == game) {
		_board->placeCardsOnBoard(_player1.get(), _player2.get(), window);
	}
	else if (state == menu) {

		// Render and draw game name
		sf::Text txt;
		txt.setFont(GameParameters::font);
		txt.setCharacterSize(32);
		txt.setPosition(Board::gridToPixels(9, 2));
		txt.setColor(sf::Color(255, 255, 255));
		txt.setString("CABARD");
		window.draw(txt);

		// Render pvp start button
		sf::RectangleShape startButton;
		startButton.setPosition(Board::gridToPixels(16, 4));
		startButton.setSize(Board::gridToPixels(5, 2));
		startButton.setFillColor(sf::Color::Red);
		window.draw(startButton);

		_startButton = startButton;

		// Text on start button
		sf::Text buttonTxt;
		buttonTxt.setFont(GameParameters::font);
		buttonTxt.setCharacterSize(16);
		buttonTxt.setPosition(Board::gridToPixels(16, 5));
		buttonTxt.setColor(sf::Color(255, 255, 255));
		buttonTxt.setString("Start PvP");
		window.draw(buttonTxt);

		// Render ai start button
		sf::RectangleShape startButtonAi;
		startButtonAi.setPosition(Board::gridToPixels(3, 4));
		startButtonAi.setSize(Board::gridToPixels(5, 2));
		startButtonAi.setFillColor(sf::Color::Blue);
		window.draw(startButtonAi);

		_startButtonAi = startButtonAi;

		// Render ai start button
		sf::Text buttonTxtAi;
		buttonTxtAi.setFont(GameParameters::font);
		buttonTxtAi.setCharacterSize(16);
		buttonTxtAi.setPosition(Board::gridToPixels(3, 5));
		buttonTxtAi.setColor(sf::Color(255, 255, 255));
		buttonTxtAi.setString("Start Ai");
		window.draw(buttonTxtAi);
	}
	else {
		//Rendering for game over goes in here
		sf::Text txt;
		txt.setFont(GameParameters::font);
		txt.setCharacterSize(32);
		txt.setPosition(Board::gridToPixels(9, 2));
		txt.setColor(sf::Color(255, 255, 255));
		txt.setString("GAME OVER");
		window.draw(txt);

		txt.setFont(GameParameters::font);
		txt.setCharacterSize(32);
		txt.setPosition(Board::gridToPixels(9, 3));
		txt.setColor(sf::Color(255, 255, 255));
		std::string str;
		
		if (_player1.get()->getHealth() <= 0) {
			str = "Player 2 Won!";
		}
		else if (_player2.get()->getHealth() <= 0) {
			str = "Player 1 Won!";
		}
		else {
			str = "Game Was Forfeited";
		}

		txt.setString(str);
		window.draw(txt);

		// Render back to menu button
		sf::RectangleShape backToMenuButton;
		backToMenuButton.setPosition(Board::gridToPixels(9, 4));
		backToMenuButton.setSize(Board::gridToPixels(5, 2));
		backToMenuButton.setFillColor(sf::Color::Red);
		window.draw(backToMenuButton);

		_gameOverButton = backToMenuButton;

		sf::Text backToMenuTxt;
		backToMenuTxt.setFont(GameParameters::font);
		backToMenuTxt.setCharacterSize(16);
		backToMenuTxt.setPosition(Board::gridToPixels(9, 5));
		backToMenuTxt.setColor(sf::Color(255, 255, 255));
		backToMenuTxt.setString("Back to Menu");
		window.draw(backToMenuTxt);
	}
	
}

void GameSystem::nextTurn()
{
	if (_turn == 2 && !_skipNextTurn) {
		_maxEnergy++;

		// Loop through each players hand and deck if turn  number 11 is reached

		if (GameSystem::getMaxEnergy() == 11) {
			// PLAYER 1
			// Loop hand
			_player1.get()->turnHandAcesInto11Aces();
			// Loop deck
			_player1.get()->turnDeckAcesInto11Aces();

			// PLAYER 2
			// Loop hand
			_player2.get()->turnHandAcesInto11Aces();
			// Loop deck
			_player2.get()->turnDeckAcesInto11Aces();

			// BOARD
			// Loop board
			_board.get()->turnBoardCardsInto11Aces();
			// Loop graveyard
			_board.get()->turnGraveyardCardsInto11Aces();
		}
	}

	// Reset players damage debuffs at the end of their turn.
	_board.get()->resetDamageDebuffs(_turn == 1 ? _player1.get() : _player2.get());

	Player* player;

	if (_skipNextTurn) {
		_skipNextTurn = false;

		if (_turn == 1) {
			player = _player1.get();
		}
		else {
			player = _player2.get();
		}
	}
	else if (_turn == 1) {
		_turn = 2;
		
		player = _player2.get();
		
	}
	else {
		_turn = 1;

		player = _player1.get();
	}

	player->setCurrentEnergy(_maxEnergy);

	player->fillHand();
	_board.get()->applyAceOfClubsDamage(player);

	_board.get()->setPlayerCardsUsable(player);

	GameParameters::turnNumber = _turn;
}

// Code that is run when event is invoked.
void GameSystem::playerKilledHandler(int playerNumber) {
	std::cout << playerNumber << " died" << std::endl;
	_gameOver = true;
}

void GameSystem::raiseMaxEnergy() {
	_maxEnergy++;
}

//____________________________//
//          GETTTERS          //
//____________________________//
// Returns the next player number
int GameSystem::getNextPlayerNumber() {
	GameSystem::_playerNumber = (GameSystem::_playerNumber == 1 ? 2 : 1);
	return GameSystem::_playerNumber;
}

// Returns a pointer to player1
Player* GameSystem::getPlayer1() {
	return _player1.get();
}

// Returns a pointer to player2
Player* GameSystem::getPlayer2() {
	return _player2.get();
}

// Gets the current max energy
int GameSystem::getMaxEnergy() {
	return _maxEnergy;
}

int GameSystem::getTurn()
{
	return _turn;
}

bool GameSystem::getSkipTurn()
{
	return _skipNextTurn;
}

Board* GameSystem::getBoard()
{
	return _board.get();
}

std::map<std::string, float> GameSystem::getSizeDifference()
{
	return _sizeDifference;
}

bool GameSystem::getGameOver()
{
	return _gameOver;
}

sf::RectangleShape GameSystem::getStartButton()
{
	return _startButton;
}

sf::RectangleShape GameSystem::getStartButtonAi()
{
	return _startButtonAi;
}

sf::RectangleShape GameSystem::getGameOverButton()
{
	return _gameOverButton;
}

//___________________________//
//          SETTERS          //
//___________________________//
void GameSystem::setMaxEnergy(int value) {
	_maxEnergy = value;
}

void GameSystem::setSkipTurn(bool value)
{
	_skipNextTurn = value;
}

void GameSystem::setVsAI(bool value) {
	_vsAI = value;
}

void GameSystem::setGameOver(bool value)
{
	_gameOver = value;
}

void GameSystem::setSizeDifference(std::map<std::string, float> value) {
	_sizeDifference = value;
}

//___________________________________//
//          LOCAL VARIABLES          //
//___________________________________//
int GameSystem::_playerNumber = 2;
int GameSystem::_maxEnergy = GameParameters::startingEnergy;
std::map<std::string, float> GameSystem::_sizeDifference = { { "x", 1.f },{ "y", 1.f } };
bool GameSystem::_gameOver = false;