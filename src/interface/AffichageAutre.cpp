#include "Affichage.h"
#include <SFML/Window/VideoMode.hpp>

void garderTailleLibre(sf::WindowHandle) {}
void centrerSurEcran(sf::WindowHandle, sf::Vector2u) {}
float activerPleineResolution(sf::WindowHandle) {
    return 1.f;
}
sf::Vector2u tailleReelle(const sf::WindowBase& fenetre) {
    return fenetre.getSize();
}
sf::Vector2u tailleDisponible() {
    const sf::Vector2u bureau = sf::VideoMode::getDesktopMode().size;
    return {bureau.x, bureau.y * 9 / 10};
}
