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

	sf::Event event;

	bool mainMenu = true;
	gameState state = game;

	while (window.isOpen()) {

		sf::Vector2i mousePos = sf::Mouse::getPosition(window);
		mousePos.x /= system.getSizeDifference()["x"];
		mousePos.y /= system.getSizeDifference()["y"];

		if (mainMenu) {
			if (state != menu) {
				state = menu;

				window.clear();
				system.render(window, menu);
				window.display();
			}


			while (window.pollEvent(event)) {

				if (event.type == sf::Event::Closed) {
					window.close();
				}

				if (event.type == sf::Event::Resized) {

					std::map<std::string, float> diff;

					diff["x"] = (float)window.getSize().x / (float)GameParameters::windowWidth;
					diff["y"] = (float)window.getSize().y / (float)GameParameters::windowHeight;

					system.setSizeDifference(diff);

					window.clear();
					system.render(window, menu);
					window.display();
				}

				if (event.type == sf::Event::MouseButtonPressed) {

					if (event.mouseButton.button == sf::Mouse::Left) {

						if (system.getStartButton().getGlobalBounds().contains(
							static_cast<float>(mousePos.x),
							static_cast<float>(mousePos.y))) {

							system.setVsAI(false);
							mainMenu = false;
							break;
						}

						else if (system.getStartButtonAi().getGlobalBounds().contains(
							static_cast<float>(mousePos.x),
							static_cast<float>(mousePos.y))) {
							// Player 2 is controlled by the ai in this mode
							system.setVsAI(true);

							mainMenu = false;
							break;
						}

					}

				}

			}
		}

		else if (GameSystem::getGameOver()) {
			if (state != gameOver) {
				state = gameOver;

				window.clear();
				system.render(window, gameOver);
				window.display();
			}

			while (window.pollEvent(event)) {

				if (event.type == sf::Event::Closed) {
					window.close();
				}

				if (event.type == sf::Event::Resized) {

					std::map<std::string, float> diff;

					diff["x"] = (float)window.getSize().x / (float)GameParameters::windowWidth;
					diff["y"] = (float)window.getSize().y / (float)GameParameters::windowHeight;

					system.setSizeDifference(diff);

					window.clear();
					system.render(window, gameOver);
					window.display();
				}

				if (event.type == sf::Event::MouseButtonPressed) {

					if (event.mouseButton.button == sf::Mouse::Left) {

						if (system.getGameOverButton().getGlobalBounds().contains(
							static_cast<float>(mousePos.x),
							static_cast<float>(mousePos.y))) {

							mainMenu = true;
							GameSystem::setGameOver(false);
						}
					}
				}
			}
		}

		else {
			if (state != game) {
				state = game;

				system.init();

				window.clear();
				system.render(window, game);
				window.display();
			}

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
