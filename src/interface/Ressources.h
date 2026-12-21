#pragma once
#include "../moteur/Types.h"
#include "Dessin.h"
#include "Langue.h"
#include <SFML/Audio.hpp>
#include <SFML/Graphics.hpp>
#include <array>
#include <random>
#include <vector>

enum class Son { Deplacement, Capture, Echec, Fin };

class Ressources {
public:
    Ressources();

    const Police& normale() const { return normale_; }
    const Police& grasse() const { return grasse_; }
    const Police& titre() const { return titre_; }
    const sf::Texture& feutre() const { return feutre_; }
    sf::Image icone() const;

    void dessinerPiece(sf::RenderTarget& cible, echecs::Piece piece, sf::Vector2f centre, float taille,
                       std::uint8_t opacite = 255, float hauteurOmbre = 0.f) const;
    void dessinerCadre(sf::RenderTarget& cible, const sf::FloatRect& zone, float epaisseur) const;
    void dessinerCase(sf::RenderTarget& cible, int c, sf::Vector2f position, float cote) const;

    void jouer(Son son);
    float densite() const { return densite_; }
    void definirDensite(float densite) { densite_ = densite; }
    Langue langue() const { return langue_; }
    void definirLangue(Langue langue) { langue_ = langue; }
    bool droiteAGauche() const { return langue_ == Langue::Arabe; }
    std::string texte(Texte cle) const { return traduire(langue_, cle); }
    bool muet() const { return muet_; }
    void basculerMuet() { muet_ = !muet_; }

private:
    Police normale_, grasse_, titre_;
    std::array<std::array<sf::Texture, 6>, 2> pieces_;
    std::array<sf::Texture, 6> ombres_;
    sf::Texture boisClair_, boisSombre_, feutre_;
    std::array<std::vector<sf::SoundBuffer>, 4> tampons_;
    std::array<std::vector<sf::Sound>, 4> sons_;
    std::mt19937 alea_{std::random_device{}()};
    float densite_ = 1.f;
    Langue langue_ = Langue::Francais;
    bool muet_ = false;
};
