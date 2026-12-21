#include "Fenetre.h"
#include "Affichage.h"
#include "Preferences.h"
#include <algorithm>

Fenetre::Fenetre() {
    const sf::Vector2u place = tailleDisponible();
    sf::ContextSettings reglages;
    reglages.antiAliasingLevel = 8;
    fenetre_.create(sf::VideoMode({std::min(1180u, place.x * 95 / 100), std::min(780u, place.y * 97 / 100)}),
                    sf::String(L"Échecs"), sf::Style::Default, sf::State::Windowed, reglages);
    garderTailleLibre(fenetre_.getNativeHandle());
    fenetre_.setMinimumSize(sf::Vector2u{620, 480});
    fenetre_.setFramerateLimit(60);
    centrerSurEcran(fenetre_.getNativeHandle(), {1180, 760});
    pixels_ = fenetre_.getSize();
    application_ = std::make_unique<Application>(pixels_);
    langue_ = lireLangue();
    application_->definirLangue(langue_);
    afficherTitre();
    fenetre_.setIcon(application_->icone());
    adapterTaille();
}

void Fenetre::afficherTitre() {
    const std::string titre = traduire(langue_, Texte::Titre);
    fenetre_.setTitle(sf::String::fromUtf8(titre.begin(), titre.end()));
}

void Fenetre::adapterTaille() {
    const sf::Vector2u reelle = tailleReelle(fenetre_);
    if (reelle.x > 0 && reelle.y > 0 && reelle != fenetre_.getSize()) fenetre_.setSize(reelle);
    (void)fenetre_.setActive(true);
    echelle_ = activerPleineResolution(fenetre_.getNativeHandle());
    const sf::Vector2u pixels(sf::Vector2f(fenetre_.getSize()) * echelle_);
    application_->definirDensite(echelle_);
    if (pixels == pixels_) return;
    pixels_ = pixels;
    application_->traiter(sf::Event::Resized{pixels_});
}

sf::Event Fenetre::convertir(sf::Event e) const {
    const auto enPixels = [&](sf::Vector2i p) { return sf::Vector2i(sf::Vector2f(p) * echelle_); };
    if (auto* m = e.getIf<sf::Event::MouseMoved>()) return sf::Event::MouseMoved{enPixels(m->position)};
    if (auto* m = e.getIf<sf::Event::MouseButtonPressed>())
        return sf::Event::MouseButtonPressed{m->button, enPixels(m->position)};
    if (auto* m = e.getIf<sf::Event::MouseButtonReleased>())
        return sf::Event::MouseButtonReleased{m->button, enPixels(m->position)};
    if (auto* m = e.getIf<sf::Event::MouseWheelScrolled>())
        return sf::Event::MouseWheelScrolled{m->wheel, m->delta, enPixels(m->position)};
    return e;
}

void Fenetre::uneImage() {
    while (const auto e = fenetre_.pollEvent())
        if (!e->is<sf::Event::Resized>()) application_->traiter(convertir(*e));
    if (application_->veutQuitter()) {
        fenetre_.close();
        return;
    }
    if (application_->langue() != langue_) {
        langue_ = application_->langue();
        afficherTitre();
        enregistrerLangue(langue_);
    }
    adapterTaille();
    application_->mettreAJour(horloge_.restart().asSeconds());
    application_->dessiner(fenetre_);
    fenetre_.display();
}
