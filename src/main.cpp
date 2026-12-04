#include "game_parameters.h"
#include "player.h"
#include "game_system.h"
#include "deck.h"
#include "card.h"
#include "testing.h"
#include "board.h"
#include <iostream>
#include <SFML/Graphics.hpp>

int main()
{
	GameSystem system;
	system.init();

	sf::RenderWindow window(
		sf::VideoMode({ (unsigned)GameParameters::windowWidth,
		(unsigned)GameParameters::windowHeight }),
		"Cabard");

	// State machine?

	// START

	sf::Event event;

	// Render bg colour
	window.clear(sf::Color(0, 0, 0));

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

	// Render ai start button
	sf::Text buttonTxtAi;
	buttonTxt.setFont(GameParameters::font);
	buttonTxt.setCharacterSize(16);
	buttonTxt.setPosition(Board::gridToPixels(3, 5));
	buttonTxt.setColor(sf::Color(255, 255, 255));
	buttonTxt.setString("Start Ai");
	window.draw(buttonTxt);

	window.display();

	bool mainMenu = true;

	while (window.isOpen()) {
		if (mainMenu) {
			while (window.pollEvent(event)) {

				sf::Vector2i mousePos = sf::Mouse::getPosition(window);

				if (event.type == sf::Event::Closed) {
					window.close();
				}

				if (event.type == sf::Event::MouseButtonPressed) {

					if (event.mouseButton.button == sf::Mouse::Left) {

						if (startButton.getGlobalBounds().contains(
							static_cast<float>(mousePos.x),
							static_cast<float>(mousePos.y))) {

							window.clear();
							system.render(window);
							window.display();

							mainMenu = false;
							break;
						}

						else if (startButtonAi.getGlobalBounds().contains(
							static_cast<float>(mousePos.x),
							static_cast<float>(mousePos.y))) {
							// Player 2 is controlled by the ai in this mode
							system.getPlayer2()->setIsAI(true);
							window.clear();
							system.render(window);
							window.display();

							mainMenu = false;
							break;
						}

					}

				}

			}
		}
		else if (GameSystem::getGameOver()) {

		}

		else {
			//Calculate dt
			static sf::Clock clock;
			const float dt = clock.restart().asSeconds();

			system.update(dt, window);

			sf::sleep(sf::seconds(0.017f));
		}
	}

	// Start to break off tests in main to keep everything tidy
	/*
	Testing::mockup_round();
	Testing::kill_player();
	Testing::test_deck_attributes();
	Testing::develop_effect_testing();
	Testing::fill_player_hand();
	Testing::testing_effects_stuff();
	*/
}
