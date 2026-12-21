#pragma once
#include "EcranJeu.h"
#include <memory>

class Application {
public:
    explicit Application(sf::Vector2u taille);
    void traiter(const sf::Event& evenement);
    void mettreAJour(float secondes);
    void dessiner(sf::RenderTarget& cible);
    void definirDensite(float densite);
    Langue langue() const { return ressources_.langue(); }
    void definirLangue(Langue langue);
    sf::Image icone() const { return ressources_.icone(); }
    bool veutQuitter() const { return quitter_; }

    EcranJeu* jeu() { return jeu_.get(); }
    EcranMenu& menu() { return menu_; }
    void demarrer(const Configuration& config, const echecs::Position& depart = echecs::Position());

private:
    Ressources ressources_;
    EcranMenu menu_;
    std::unique_ptr<EcranJeu> jeu_;
    sf::Vector2f taille_;
    bool quitter_ = false;
};
