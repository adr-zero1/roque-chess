#include "Application.h"
#include <memory>

Application::Application(sf::Vector2u taille) : menu_(ressources_), taille_(taille) {
    menu_.redimensionner(taille_);
}

void Application::definirDensite(float densite) {
    if (densite == ressources_.densite()) return;
    ressources_.definirDensite(densite);
    menu_.redimensionner(taille_);
    if (jeu_) jeu_->redimensionner(taille_);
}

void Application::definirLangue(Langue langue) {
    ressources_.definirLangue(langue);
    menu_.redimensionner(taille_);
    if (jeu_) jeu_->redimensionner(taille_);
}

void Application::demarrer(const Configuration& config, const echecs::Position& depart) {
    jeu_.reset();
    jeu_ = std::make_unique<EcranJeu>(ressources_, config, taille_, depart);
}

void Application::traiter(const sf::Event& e) {
    if (e.is<sf::Event::Closed>()) {
        quitter_ = true;
        return;
    }
    if (const auto* r = e.getIf<sf::Event::Resized>()) {
        if (r->size.x == 0 || r->size.y == 0) return;
        taille_ = sf::Vector2f(r->size);
        menu_.redimensionner(taille_);
        if (jeu_) jeu_->redimensionner(taille_);
        return;
    }
    if (const auto* k = e.getIf<sf::Event::KeyPressed>(); k && k->code == sf::Keyboard::Key::L) {
        definirLangue(langueSuivante(ressources_.langue()));
        return;
    }
    if (jeu_) {
        if (jeu_->traiter(e) == EcranJeu::Demande::Menu) {
            jeu_.reset();
            menu_.redimensionner(taille_);
        }
        return;
    }
    switch (menu_.traiter(e)) {
        case EcranMenu::Demande::Jouer:
            demarrer(menu_.configuration());
            break;
        case EcranMenu::Demande::Quitter:
            quitter_ = true;
            break;
        case EcranMenu::Demande::Rien:
            break;
    }
}

void Application::mettreAJour(float secondes) {
    if (jeu_) jeu_->mettreAJour(secondes);
}

void Application::dessiner(sf::RenderTarget& cible) {
    cible.setView(vuePixels(cible, taille_, {{0.f, 0.f}, taille_}));
    dessinerFeutre(cible, taille_, ressources_.feutre(), taille_.y / 700.f);
    if (jeu_)
        jeu_->dessiner(cible);
    else
        menu_.dessiner(cible);
}
