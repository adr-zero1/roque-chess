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
    Francais,
    Anglais,
    Arabe,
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

std::string nomCadence(Langue langue, Cadence c) {
    if (!c.increment) return nomMinutes(langue, c.minutes);
    return std::to_string(c.minutes) + " | " + std::to_string(c.increment);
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
    const float bord = 4.f * s, lLangue = 56.f * s;
    const sf::FloatRect piste{{x + largeur - 3.f * lLangue - 2.f * bord, titre_.y - 20.f * s},
                              {3.f * lLangue + 2.f * bord, 40.f * s}};
    pistes_.push_back(piste);
    static const char* const noms[kNombreLangues] = {"FR", "EN", "عربي"};
    for (int i = 0; i < kNombreLangues; ++i)
        boutons_.push_back({Francais + i,
                            {piste.position + sf::Vector2f{bord + i * lLangue, bord}, {lLangue, 32.f * s}},
                            noms[i],
                            true,
                            static_cast<int>(ressources_.langue()) == i,
                            StyleBouton::Segment});
    y += 104.f * s;

    const auto rangee = [&](const std::string& nom,
                            const std::vector<std::tuple<int, std::string, bool>>& choix) {
        if (nom.empty()) {
            y -= 22.f * s;
        } else {
            etiquettes_.push_back({nom, {x, y}});
            y += 17.f * s;
        }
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
    rangee(ressources_.texte(Texte::Adversaire),
           {{ContreIA, ressources_.texte(Texte::Ordinateur), config_.contreIA},
            {DeuxJoueurs, ressources_.texte(Texte::DeuxJoueurs), !config_.contreIA}});
    if (config_.contreIA) {
        rangee(ressources_.texte(Texte::Niveau),
               {{Facile, ressources_.texte(Texte::Facile), config_.niveau == Niveau::Facile},
                {Moyen, ressources_.texte(Texte::Moyen), config_.niveau == Niveau::Moyen},
                {Difficile, ressources_.texte(Texte::Difficile), config_.niveau == Niveau::Difficile}});
        rangee(ressources_.texte(Texte::VousJouez),
               {{Blancs, ressources_.texte(Texte::Blancs), config_.couleur == ChoixCouleur::Blancs},
                {Noirs, ressources_.texte(Texte::Noirs), config_.couleur == ChoixCouleur::Noirs},
                {Hasard, ressources_.texte(Texte::AuHasard), config_.couleur == ChoixCouleur::Hasard}});
    }
    const int groupe = categorie(config_.minutes);
    rangee(ressources_.texte(Texte::Cadence), {{SansLimite, ressources_.texte(Texte::SansLimite), groupe < 0},
                                               {Bullet, ressources_.texte(Texte::Bullet), groupe == 0},
                                               {Blitz, ressources_.texte(Texte::Blitz), groupe == 1},
                                               {Rapide, ressources_.texte(Texte::Rapide), groupe == 2}});
    if (groupe >= 0) {
        std::vector<std::tuple<int, std::string, bool>> choix;
        for (int i = 0; i < 3; ++i) {
            const Cadence c = kCadences[groupe][i];
            choix.push_back({PremiereCadence + i, nomCadence(ressources_.langue(), c),
                             c.minutes == config_.minutes && c.increment == config_.increment});
        }
        rangee("", choix);
    }
    boutons_.push_back({Jouer,
                        {{x, y}, {largeur, 56.f * s}},
                        ressources_.texte(Texte::Jouer),
                        true,
                        false,
                        StyleBouton::Principal});
    y += 66.f * s;
    boutons_.push_back({BasculerSon,
                        {{x, y}, {largeur / 2.f, 38.f * s}},
                        ressources_.texte(ressources_.muet() ? Texte::SonCoupe : Texte::SonActive),
                        true,
                        false,
                        StyleBouton::Texte});
    boutons_.push_back({Quitter,
                        {{x + largeur / 2.f, y}, {largeur / 2.f, 38.f * s}},
                        ressources_.texte(Texte::Quitter),
                        true,
                        false,
                        StyleBouton::Texte});
    if (ressources_.droiteAGauche()) refleter();
}

void EcranMenu::refleter() {
    const auto miroir = [&](sf::FloatRect& zone) {
        zone.position.x = taille_.x - zone.position.x - zone.size.x;
    };
    for (Bouton& b : boutons_)
        miroir(b.zone);
    for (sf::FloatRect& piste : pistes_)
        miroir(piste);
    for (auto& [nom, position] : etiquettes_)
        position.x = taille_.x - position.x;
    titre_.x = taille_.x - titre_.x;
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
        case Francais:
        case Anglais:
        case Arabe:
            ressources_.definirLangue(static_cast<Langue>(action - Francais));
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
    const float gauche = std::round((largeurPlateau_ + marge - bloc) / 2.f);
    const sf::Vector2f origine{(ressources_.droiteAGauche() ? taille_.x - gauche - bloc : gauche) + cadre,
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
    const Aligne debut = ressources_.droiteAGauche() ? Aligne::Droite : Aligne::Gauche;
    if (largeurPlateau_ > 0.f) dessinerPlateau(cible);
    dessinerTexte(cible, ressources_.titre(), ressources_.texte(Texte::Titre), 62.f * s, titre_,
                  theme::ivoire, debut);
    for (const auto& [nom, position] : etiquettes_)
        dessinerTexte(cible, ressources_.normale(), nom, 15.f * s, position, theme::ivoireDoux, debut);
    for (const sf::FloatRect& piste : pistes_)
        dessinerRect(cible, piste, 9.f * s, {5, 14, 11, 130});
    for (const Bouton& b : boutons_)
        dessinerBouton(cible, ressources_.grasse(), b, (b.style == StyleBouton::Principal ? 19.f : 16.f) * s,
                       s, souris_);
}
