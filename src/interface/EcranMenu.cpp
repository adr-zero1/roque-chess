#include "EcranMenu.h"
#include <algorithm>
#include <cmath>
#include <tuple>
#include <utility>

using namespace echecs;

namespace {
enum Action {
    DeuxJoueurs = 1,
    ContreIA,
    Facile,
    Moyen,
    Difficile,
    Blancs,
    Noirs,
    Hasard,
    SansLimite,
    Bullet,
    Blitz,
    Rapide,
    PremiereCadence,
    DeuxiemeCadence,
    TroisiemeCadence,
    Jouer,
    BasculerSon,
    Quitter
};

struct Cadence {
    int minutes;
    int increment;
};
constexpr Cadence kCadences[3][3] = {
    {{1, 0}, {1, 1}, {2, 1}},
    {{3, 0}, {3, 2}, {5, 0}},
    {{10, 0}, {15, 10}, {30, 0}},
};

int categorie(int minutes) {
    return minutes == 0 ? -1 : minutes < 3 ? 0 : minutes < 10 ? 1 : 2;
}

std::string nomCadence(Cadence c) {
    const std::string minutes = std::to_string(c.minutes);
    return c.increment ? minutes + " | " + std::to_string(c.increment) : minutes + " min";
}
}

void EcranMenu::redimensionner(sf::Vector2f taille) {
    taille_ = taille;
    disposer();
}

void EcranMenu::disposer() {
    boutons_.clear();
    etiquettes_.clear();
    pistes_.clear();
    echelle_ = std::clamp(std::min(taille_.x / 1120.f, taille_.y / 744.f), 0.7f * ressources_.densite(),
                          1.12f * ressources_.densite());
    const float s = echelle_, largeur = std::min(430.f * s, taille_.x - 40.f * s), marge = 56.f * s,
                hauteur = 644.f * s;
    const float reste = taille_.x - largeur - 2.f * marge;
    largeurPlateau_ = reste > 280.f * s ? reste : 0.f;
    const float x =
        std::round(largeurPlateau_ > 0.f ? taille_.x - marge - largeur : (taille_.x - largeur) / 2.f);
    float y = std::round(std::max(12.f * s, (taille_.y - hauteur) / 2.f));
    titre_ = {x, y + 34.f * s};
    y += 104.f * s;

    const auto rangee = [&](const std::string& nom,
                            const std::vector<std::tuple<int, std::string, bool>>& choix) {
        if (nom.empty()) {
            y -= 22.f * s;
        } else {
            etiquettes_.push_back({nom, {x, y}});
            y += 17.f * s;
        }
        const float bord = 4.f * s;
        pistes_.push_back({{x, y}, {largeur, 46.f * s}});
        const float l = (largeur - 2.f * bord) / choix.size();
        for (std::size_t i = 0; i < choix.size(); ++i) {
            const auto& [action, libelle, choisi] = choix[i];
            boutons_.push_back({action,
                                {{x + bord + i * l, y + bord}, {l, 38.f * s}},
                                libelle,
                                true,
                                choisi,
                                StyleBouton::Segment});
        }
        y += 76.f * s;
    };
    rangee("Adversaire",
           {{ContreIA, "Ordinateur", config_.contreIA}, {DeuxJoueurs, "2 joueurs", !config_.contreIA}});
    if (config_.contreIA) {
        rangee("Niveau", {{Facile, "Facile", config_.niveau == Niveau::Facile},
                          {Moyen, "Moyen", config_.niveau == Niveau::Moyen},
                          {Difficile, "Difficile", config_.niveau == Niveau::Difficile}});
        rangee("Vous jouez", {{Blancs, "Blancs", config_.couleur == ChoixCouleur::Blancs},
                              {Noirs, "Noirs", config_.couleur == ChoixCouleur::Noirs},
                              {Hasard, "Au hasard", config_.couleur == ChoixCouleur::Hasard}});
    }
    const int groupe = categorie(config_.minutes);
    rangee("Cadence", {{SansLimite, "Sans limite", groupe < 0},
                       {Bullet, "Bullet", groupe == 0},
                       {Blitz, "Blitz", groupe == 1},
                       {Rapide, "Rapide", groupe == 2}});
    if (groupe >= 0) {
        std::vector<std::tuple<int, std::string, bool>> choix;
        for (int i = 0; i < 3; ++i) {
            const Cadence c = kCadences[groupe][i];
            choix.push_back({PremiereCadence + i, nomCadence(c),
                             c.minutes == config_.minutes && c.increment == config_.increment});
        }
        rangee("", choix);
    }
    boutons_.push_back({Jouer, {{x, y}, {largeur, 56.f * s}}, "Jouer", true, false, StyleBouton::Principal});
    y += 66.f * s;
    boutons_.push_back({BasculerSon,
                        {{x, y}, {largeur / 2.f, 38.f * s}},
                        ressources_.muet() ? "Son coupé" : "Son activé",
                        true,
                        false,
                        StyleBouton::Texte});
    boutons_.push_back({Quitter,
                        {{x + largeur / 2.f, y}, {largeur / 2.f, 38.f * s}},
                        "Quitter",
                        true,
                        false,
                        StyleBouton::Texte});
}

EcranMenu::Demande EcranMenu::executer(int action) {
    const auto choisirCadence = [&](Cadence c) {
        config_.minutes = c.minutes;
        config_.increment = c.increment;
    };
    switch (action) {
        case ContreIA:
            config_.contreIA = true;
            break;
        case DeuxJoueurs:
            config_.contreIA = false;
            break;
        case Facile:
            config_.niveau = Niveau::Facile;
            break;
        case Moyen:
            config_.niveau = Niveau::Moyen;
            break;
        case Difficile:
            config_.niveau = Niveau::Difficile;
            break;
        case Blancs:
            config_.couleur = ChoixCouleur::Blancs;
            break;
        case Noirs:
            config_.couleur = ChoixCouleur::Noirs;
            break;
        case Hasard:
            config_.couleur = ChoixCouleur::Hasard;
            break;
        case SansLimite:
            choisirCadence({0, 0});
            break;
        case Bullet:
        case Blitz:
        case Rapide:
            choisirCadence(kCadences[action - Bullet][0]);
            break;
        case PremiereCadence:
        case DeuxiemeCadence:
        case TroisiemeCadence:
            choisirCadence(kCadences[categorie(config_.minutes)][action - PremiereCadence]);
            break;
        case BasculerSon:
            ressources_.basculerMuet();
            break;
        case Jouer:
            return Demande::Jouer;
        case Quitter:
            return Demande::Quitter;
        default:
            break;
    }
    disposer();
    return Demande::Rien;
}

EcranMenu::Demande EcranMenu::traiter(const sf::Event& e) {
    if (const auto* m = e.getIf<sf::Event::MouseMoved>()) souris_ = sf::Vector2f(m->position);
    if (const auto* m = e.getIf<sf::Event::MouseButtonPressed>(); m && m->button == sf::Mouse::Button::Left) {
        souris_ = sf::Vector2f(m->position);
        const Bouton* b = boutonSous(boutons_, souris_);
        presse_ = b ? b->action : 0;
    }
    if (const auto* m = e.getIf<sf::Event::MouseButtonReleased>();
        m && m->button == sf::Mouse::Button::Left) {
        souris_ = sf::Vector2f(m->position);
        const Bouton* b = boutonSous(boutons_, souris_);
        const int presse = std::exchange(presse_, 0);
        if (b && b->action == presse) return executer(presse);
    }
    if (const auto* k = e.getIf<sf::Event::KeyPressed>()) {
        if (k->code == sf::Keyboard::Key::Enter) return Demande::Jouer;
        if (k->code == sf::Keyboard::Key::M) return executer(BasculerSon);
    }
    return Demande::Rien;
}

void EcranMenu::dessinerPlateau(sf::RenderTarget& cible) const {
    static const Position mat = *Position::depuisFen("1n1Rkb1r/p4ppp/4q3/4p1B1/4P3/8/PPP2PPP/2K5 b k - 0 1");
    constexpr float kEpaisseur = 0.36f, kCases = 8.f + 2.f * kEpaisseur;
    const float marge = 48.f * echelle_;
    const float cote = std::floor(std::min(largeurPlateau_ - marge, taille_.y - 2.f * marge) / kCases),
                cadre = std::round(cote * kEpaisseur);
    const float bloc = 8.f * cote + 2.f * cadre;
    const sf::Vector2f origine{std::round((largeurPlateau_ + marge - bloc) / 2.f) + cadre,
                               std::round((taille_.y - bloc) / 2.f) + cadre};
    ressources_.dessinerCadre(
        cible, {origine - sf::Vector2f{cadre, cadre}, {8.f * cote + 2.f * cadre, 8.f * cote + 2.f * cadre}},
        cadre);
    const auto position = [&](int c) {
        return origine + sf::Vector2f(sf::Vector2i{colonneDe(c), 7 - rangeeDe(c)}) * cote;
    };
    for (int c = 0; c < 64; ++c)
        ressources_.dessinerCase(cible, c, position(c), cote);
    for (int c = 0; c < 64; ++c)
        ressources_.dessinerPiece(cible, mat.piece(c), position(c) + sf::Vector2f{cote / 2.f, cote / 2.f},
                                  cote * 0.92f, 255, 0.05f);
}

void EcranMenu::dessiner(sf::RenderTarget& cible) const {
    const float s = echelle_;
    if (largeurPlateau_ > 0.f) dessinerPlateau(cible);
    dessinerTexte(cible, ressources_.titre(), "Échecs", 62.f * s, titre_, theme::ivoire);
    for (const auto& [nom, position] : etiquettes_)
        dessinerTexte(cible, ressources_.normale(), nom, 15.f * s, position, theme::ivoireDoux);
    for (const sf::FloatRect& piste : pistes_)
        dessinerRect(cible, piste, 9.f * s, {5, 14, 11, 130});
    for (const Bouton& b : boutons_)
        dessinerBouton(cible, ressources_.grasse(), b, (b.style == StyleBouton::Principal ? 19.f : 16.f) * s,
                       s, souris_);
}
