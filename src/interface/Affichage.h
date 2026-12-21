#pragma once
#include <SFML/Window/WindowBase.hpp>
#include <SFML/Window/WindowHandle.hpp>
#include <SFML/System/Vector2.hpp>

void garderTailleLibre(sf::WindowHandle fenetre);
void centrerSurEcran(sf::WindowHandle fenetre, sf::Vector2u tailleMax);
float activerPleineResolution(sf::WindowHandle fenetre);

sf::Vector2u tailleReelle(const sf::WindowBase& fenetre);

sf::Vector2u tailleDisponible();
