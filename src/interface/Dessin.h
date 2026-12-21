#pragma once
#include <SFML/Graphics.hpp>
#include <string>
#include <vector>

namespace theme {
inline const sf::Color feutreClair{40, 74, 60};
inline const sf::Color feutreSombre{14, 29, 24};
inline const sf::Color ivoire{243, 236, 219};
inline const sf::Color ivoireDoux{168, 184, 170};
inline const sf::Color papier{244, 237, 220};
inline const sf::Color encre{38, 43, 38};
inline const sf::Color encreDouce{112, 108, 94};
inline const sf::Color laiton{216, 170, 88};
inline const sf::Color laitonClair{232, 190, 112};
inline const sf::Color alerte{244, 132, 108};
}

enum class Aligne { Gauche, Centre, Droite };
enum class StyleBouton { Discret, Principal, Segment, Texte, Papier, PapierPrincipal };

struct Police {
    sf::Font latine;
    sf::Font arabe;
};

struct Bouton {
    int action = 0;
    sf::FloatRect zone;
    std::string libelle;
    bool actif = true;
    bool choisi = false;
    StyleBouton style = StyleBouton::Discret;
};

void dessinerRect(sf::RenderTarget& cible, const sf::FloatRect& zone, float rayon, sf::Color couleur,
                  float contour = 0.f, sf::Color couleurContour = sf::Color::Transparent);
void dessinerOmbre(sf::RenderTarget& cible, const sf::FloatRect& zone, float rayon, float etendue);
void dessinerFeutre(sf::RenderTarget& cible, sf::Vector2f taille, const sf::Texture& grain, float echelle);
void dessinerTexte(sf::RenderTarget& cible, const Police& police, const std::string& utf8, float taille,
                   sf::Vector2f position, sf::Color couleur, Aligne aligne = Aligne::Gauche,
                   float largeurMax = 0.f);
float largeurTexte(const Police& police, const std::string& utf8, float taille);
void dessinerBouton(sf::RenderTarget& cible, const Police& police, const Bouton& bouton, float taille,
                    float echelle, sf::Vector2f souris);

sf::View vuePixels(const sf::RenderTarget& cible, sf::Vector2f pixels, const sf::FloatRect& zone);
const Bouton* boutonSous(const std::vector<Bouton>& boutons, sf::Vector2f point);
