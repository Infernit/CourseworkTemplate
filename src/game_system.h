#pragma once
#include <iostream>
#include <memory>
#include <SFML/Graphics.hpp>
#include "ai_player.h"

class Player;
class Board;
class Tile;
class Card;

enum gameState {
	menu,
	game,
	gameOver
};

struct GameSystem {
//________________________________//
//          CONSTRUCTORS          //
//________________________________//
	GameSystem();
	~GameSystem();
	
//_______________________________//
//          EVENT HOOKS          //
//_______________________________//
	void hookPlayerKilled(Player* player);
	void unhookPlayerKilled(Player* player);

//___________________________//
//          METHODS          //
//___________________________//
	void init();
	void reset();
	void clean();
	void update(const float& dt, sf::RenderWindow& window);
	void render(sf::RenderWindow& window, gameState state);

	void nextTurn();
	void playerKilledHandler(int playerNumber);
	void createPlayers(bool isP2Ai);
	static void raiseMaxEnergy();

//____________________________//
//          GETTTERS          //
//____________________________//
	int getNextPlayerNumber();
	Player* getPlayer1();
	Player* getPlayer2();
	static int getMaxEnergy();
	int getTurn();
	bool getSkipTurn();
	Board* getBoard();
	static std::map<std::string, float> getSizeDifference();
	static bool getGameOver();
	sf::RectangleShape getStartButton();
	sf::RectangleShape getStartButtonAi();
	sf::RectangleShape getGameOverButton();
	
//___________________________//
//          SETTERS          //
//___________________________//
	static void setMaxEnergy(int value);
	void setSkipTurn(bool value);
	static void setGameOver(bool value);

	void setSizeDifference(std::map<std::string, float> value);
	void setVsAI(bool value);

private:
//___________________________________//
//          LOCAL VARIABLES          //
//___________________________________//
	std::unique_ptr<Player> _player1;
	std::unique_ptr<Player> _player2;
	static int _playerNumber;
	static int _maxEnergy;

	int _turn;
	bool _skipNextTurn;

	std::unique_ptr<Board> _board;

	AIPlayer _ai;
	sf::Clock _aiMoveClock;

	bool _aiTurnInProgress = false;
	bool _vsAI = false;

	bool _draggingCard;

	Card* _cardBeingDragged;
	sf::Sprite* _cardSpriteBeingDragged;
	Tile* _tileBeingDragged;
	std::vector<Card>* _cardDraggedFrom;

	static std::map<std::string, float> _sizeDifference;

	sf::RectangleShape _startButton;
	sf::RectangleShape _startButtonAi;
	sf::RectangleShape _gameOverButton;

	static bool _gameOver;
};