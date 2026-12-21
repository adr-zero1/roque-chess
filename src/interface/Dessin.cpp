#include "Dessin.h"
#include "Arabe.h"
#include <algorithm>
#include <cmath>

void dessinerRect(sf::RenderTarget& cible, const sf::FloatRect& zone, float rayon, sf::Color couleur,
                  float contour, sf::Color couleurContour) {
    constexpr int kPointsParCoin = 8;
    constexpr float kPi = 3.14159265f;
    rayon = std::min({rayon, zone.size.x / 2.f, zone.size.y / 2.f});
    sf::ConvexShape forme(4 * kPointsParCoin);
    const sf::Vector2f centres[4] = {
        {zone.position.x + zone.size.x - rayon, zone.position.y + zone.size.y - rayon},
        {zone.position.x + rayon, zone.position.y + zone.size.y - rayon},
        {zone.position.x + rayon, zone.position.y + rayon},
        {zone.position.x + zone.size.x - rayon, zone.position.y + rayon}};
    for (int coin = 0; coin < 4; ++coin)
        for (int i = 0; i < kPointsParCoin; ++i) {
            const float angle = (coin + static_cast<float>(i) / (kPointsParCoin - 1)) * kPi / 2.f;
            forme.setPoint(coin * kPointsParCoin + i,
                           centres[coin] + sf::Vector2f{std::cos(angle) * rayon, std::sin(angle) * rayon});
        }
    forme.setFillColor(couleur);
    if (contour > 0.f) {
        forme.setOutlineThickness(-contour);
        forme.setOutlineColor(couleurContour);
    }
    cible.draw(forme);
}

namespace {

unsigned taillePolice(float taille) {
    return std::max(8u, static_cast<unsigned>(std::lround(taille)));
}

sf::Text composer(const Police& police, const std::u32string& chaine, unsigned pixels) {
    if (contientArabe(chaine)) return sf::Text(police.arabe, mettreEnFormeArabe(chaine), pixels);
    return sf::Text(police.latine, chaine, pixels);
}

std::u32string decoder(const std::string& utf8) {
    return sf::String::fromUtf8(utf8.begin(), utf8.end()).toUtf32();
}

}

float largeurTexte(const Police& police, const std::string& utf8, float taille) {
    return composer(police, decoder(utf8), taillePolice(taille)).getLocalBounds().size.x;
}

void dessinerTexte(sf::RenderTarget& cible, const Police& police, const std::string& utf8, float taille,
                   sf::Vector2f position, sf::Color couleur, Aligne aligne, float largeurMax) {
    const unsigned pixels = taillePolice(taille);
    std::u32string chaine = decoder(utf8);
    sf::Text texte = composer(police, chaine, pixels);
    if (largeurMax > 0.f)
        while (texte.getLocalBounds().size.x > largeurMax && chaine.size() > 1) {
            chaine.pop_back();
            texte = composer(police, chaine + U'\u2026', pixels);
        }
    texte.setFillColor(couleur);
    const auto bornes = texte.getLocalBounds();
    float x = position.x - bornes.position.x;
    if (aligne == Aligne::Centre) x -= bornes.size.x / 2.f;
    if (aligne == Aligne::Droite) x -= bornes.size.x;
    texte.setPosition({std::round(x), std::round(position.y + 0.35f * pixels - pixels)});
    cible.draw(texte);
}

void dessinerOmbre(sf::RenderTarget& cible, const sf::FloatRect& zone, float rayon, float etendue) {
    constexpr int kCouches = 12;
    for (int i = kCouches; i > 0; --i) {
        const float e = etendue * i / kCouches;
        dessinerRect(cible,
                     {{zone.position.x - e, zone.position.y - e + etendue * 0.35f},
                      {zone.size.x + 2.f * e, zone.size.y + 2.f * e}},
                     rayon + e, {4, 10, 8, 13});
    }
}

void dessinerFeutre(sf::RenderTarget& cible, sf::Vector2f taille, const sf::Texture& grain, float echelle) {
    constexpr int kSegments = 64;
    const sf::Vector2f centre = taille * 0.5f;
    const float rayon = centre.length() * 1.02f;
    sf::VertexArray halo(sf::PrimitiveType::TriangleFan, kSegments + 2);
    halo[0] = {centre, theme::feutreClair, {}};
    for (int i = 0; i <= kSegments; ++i) {
        const float a = i * 6.2831853f / kSegments;
        halo[i + 1] = {centre + sf::Vector2f{std::cos(a), std::sin(a)} * rayon, theme::feutreSombre, {}};
    }
    cible.clear(theme::feutreSombre);
    cible.draw(halo);

    const sf::Vector2f motif = taille / std::max(1.f, echelle);
    sf::VertexArray surface(sf::PrimitiveType::TriangleStrip, 4);
    surface[0] = {{0.f, 0.f}, sf::Color::White, {0.f, 0.f}};
    surface[1] = {{taille.x, 0.f}, sf::Color::White, {motif.x, 0.f}};
    surface[2] = {{0.f, taille.y}, sf::Color::White, {0.f, motif.y}};
    surface[3] = {taille, sf::Color::White, motif};
    cible.draw(surface, &grain);
}

void dessinerBouton(sf::RenderTarget& cible, const Police& police, const Bouton& b, float taille,
                    float echelle, sf::Vector2f souris) {
    const bool survol = b.actif && b.zone.contains(souris);
    const float rayon = 6.f * echelle;
    sf::Color fond = sf::Color::Transparent, contour = sf::Color::Transparent, texte = theme::ivoire;
    switch (b.style) {
        case StyleBouton::Discret:
            fond = {255, 255, 255, static_cast<std::uint8_t>(!b.actif ? 7 : survol ? 38 : 18)};
            if (!b.actif) texte = {243, 236, 219, 80};
            break;
        case StyleBouton::Principal:
            fond = survol ? theme::laitonClair : theme::laiton;
            texte = theme::encre;
            break;
        case StyleBouton::Segment:
            if (b.choisi) {
                fond = theme::papier;
                texte = theme::encre;
            } else {
                fond = {255, 255, 255, static_cast<std::uint8_t>(survol ? 22 : 0)};
                texte = survol ? theme::ivoire : theme::ivoireDoux;
            }
            break;
        case StyleBouton::Texte:
            texte = survol ? theme::ivoire : theme::ivoireDoux;
            break;
        case StyleBouton::Papier:
            fond = {38, 43, 38, static_cast<std::uint8_t>(survol ? 26 : 0)};
            contour = {38, 43, 38, 90};
            texte = theme::encre;
            break;
        case StyleBouton::PapierPrincipal:
            fond = survol ? sf::Color(48, 98, 78) : sf::Color(36, 76, 60);
            break;
    }
    if (fond.a || contour.a)
        dessinerRect(cible, b.zone, rayon, fond, contour.a ? std::max(1.f, 1.2f * echelle) : 0.f, contour);
    dessinerTexte(cible, police, b.libelle, taille, b.zone.getCenter(), texte, Aligne::Centre,
                  b.zone.size.x - 10.f * echelle);
}

sf::View vuePixels(const sf::RenderTarget& cible, sf::Vector2f pixels, const sf::FloatRect& zone) {
    const sf::Vector2f points(cible.getSize());
    sf::View vue(zone);
    const sf::Vector2f origine{zone.position.x, zone.position.y + points.y - pixels.y};
    vue.setViewport({origine.componentWiseDiv(points), zone.size.componentWiseDiv(points)});
    return vue;
}

const Bouton* boutonSous(const std::vector<Bouton>& boutons, sf::Vector2f point) {
    for (const Bouton& b : boutons)
        if (b.actif && b.zone.contains(point)) return &b;
    return nullptr;
}
