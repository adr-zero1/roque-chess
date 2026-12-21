#pragma once
#include "Application.h"

class Fenetre {
public:
    Fenetre();
    bool ouverte() const { return fenetre_.isOpen(); }
    void uneImage();

    sf::RenderWindow& sfml() { return fenetre_; }
    Application& application() { return *application_; }
    float echelle() const { return echelle_; }

private:
    void adapterTaille();
    void afficherTitre();
    sf::Event convertir(sf::Event e) const;

    sf::RenderWindow fenetre_;
    float echelle_ = 1.f;
    Langue langue_ = Langue::Francais;
    sf::Vector2u pixels_;
    std::unique_ptr<Application> application_;
    sf::Clock horloge_;
};
