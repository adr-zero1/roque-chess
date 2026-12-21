#include "EcranJeu.h"
#include <algorithm>
#include <cmath>
#include <random>
#include <utility>

using namespace echecs;

namespace {
enum Action {
    Annuler = 1,
    Retourner,
    Nouvelle,
    Menu,
    BasculerSon,
    Confirmer,
    Refuser,
    Rejouer,
    VoirPlateau,
    PromoDame,
    PromoTour,
    PromoFou,
    PromoCavalier
};
constexpr float kAnimationIA = 0.32f;
constexpr int kTempsCalculMax = 2500;

}

EcranJeu::EcranJeu(Ressources& ressources, const Configuration& config, sf::Vector2f taille,
                   const Position& depart)
    : ressources_(ressources), config_(config), depart_(depart), partie_(depart), taille_(taille) {
    nouvellePartie();
}

EcranJeu::~EcranJeu() {
    arreterIA();
}

void EcranJeu::nouvellePartie() {
    arreterIA();
    partie_ = Partie(depart_);
    if (config_.couleur == ChoixCouleur::Hasard)
        humain_ = alea_() % 2 ? Couleur::Noir : Couleur::Blanc;
    else
        humain_ = config_.couleur == ChoixCouleur::Noirs ? Couleur::Noir : Couleur::Blanc;
    if (!config_.contreIA) humain_ = Couleur::Blanc;
    retourne_ = humain_ == Couleur::Noir;
    temps_ = {config_.minutes * 60.0, config_.minutes * 60.0};
    tempsAvant_.clear();
    animations_.clear();
    selection_ = -1;
    pieceTenue_ = glisse_ = false;
    modale_ = Modale::Aucune;
    apresChangement();
}

void EcranJeu::redimensionner(sf::Vector2f taille) {
    const bool enBas = defilement_ >= defilementMax() - 1.f;
    taille_ = taille;
    disposer();
    if (enBas) defilement_ = defilementMax();
}

void EcranJeu::disposer() {
    constexpr float kEpaisseur = 0.4f, kCases = 8.f + 2.f * kEpaisseur;
    const float minimum = 0.74f * ressources_.densite(), maximum = 1.15f * ressources_.densite();
    const float sLarge = std::clamp(std::min(taille_.x / 1100.f, taille_.y / 700.f), minimum, maximum);
    const float sHaut = std::clamp(std::min(taille_.x / 640.f, taille_.y / 880.f), minimum, maximum);
    const float coteLarge = std::min(taille_.x - (304.f + 84.f) * sLarge, taille_.y - 56.f * sLarge) / kCases;
    const float coteHaut = std::min(taille_.x - 48.f * sHaut, taille_.y - (244.f + 60.f) * sHaut) / kCases;
    const bool empile = coteHaut > coteLarge * 1.04f;
    echelle_ = empile ? sHaut : sLarge;
    const float s = echelle_, ecart = 10.f * s;
    cote_ = std::floor(std::max(empile ? coteHaut : coteLarge, 20.f));
    cadre_ = std::round(cote_ * kEpaisseur);
    const float plateau = 8.f * cote_, bloc = plateau + 2.f * cadre_;

    boutons_.clear();
    const auto bouton = [&](int action, sf::Vector2f position, sf::Vector2f dimension,
                            const std::string& libelle, bool actif = true,
                            StyleBouton style = StyleBouton::Discret) {
        boutons_.push_back({action, {position, dimension}, libelle, actif, false, style});
    };
    const std::string son = ressources_.texte(ressources_.muet() ? Texte::SonCoupe : Texte::SonActive);
    const float largeurSon = 100.f * s, hStatut = 36.f * s, hJoueur = 66.f * s, hBouton = 42.f * s;

    if (empile) {
        const float total = bloc + 16.f * s + 244.f * s;
        const float x = std::round((taille_.x - bloc) / 2.f);
        float y = std::round((taille_.y - total) / 2.f);
        plateau_ = {x + cadre_, y + cadre_};
        y += bloc + 16.f * s;
        zoneStatut_ = {{x, y}, {bloc - largeurSon, hStatut}};
        bouton(BasculerSon, {x + bloc - largeurSon, y}, {largeurSon, hStatut}, son, true, StyleBouton::Texte);
        y += hStatut + 8.f * s;
        const float gauche = std::round(bloc * 0.47f);
        zoneHaut_ = {{x, y}, {gauche, hJoueur}};
        zoneBas_ = {{x, y + hJoueur + ecart}, {gauche, hJoueur}};
        zoneHistorique_ = {{x + gauche + 14.f * s, y}, {bloc - gauche - 14.f * s, 2.f * hJoueur + ecart}};
        y += 2.f * hJoueur + ecart + 14.f * s;
        const float l = (bloc - 3.f * ecart) / 4.f;
        bouton(Annuler, {x, y}, {l, hBouton}, ressources_.texte(Texte::Annuler), annulationPossible());
        bouton(Retourner, {x + l + ecart, y}, {l, hBouton}, ressources_.texte(Texte::Retourner));
        bouton(Nouvelle, {x + 2.f * (l + ecart), y}, {l, hBouton}, ressources_.texte(Texte::NouvellePartie));
        bouton(Menu, {x + 3.f * (l + ecart), y}, {l, hBouton}, ressources_.texte(Texte::Menu));
    } else {
        const float l = 304.f * s, hauteur = std::max(bloc, std::min(taille_.y - 40.f * s, 470.f * s));
        const float gauche = std::round((taille_.x - bloc - 28.f * s - l) / 2.f);
        plateau_ = {gauche + cadre_, std::round((taille_.y - bloc) / 2.f) + cadre_};
        const float x = gauche + bloc + 28.f * s, haut = std::round((taille_.y - hauteur) / 2.f);
        float y = haut;
        zoneStatut_ = {{x, y}, {l - largeurSon, hStatut}};
        bouton(BasculerSon, {x + l - largeurSon, y}, {largeurSon, hStatut}, son, true, StyleBouton::Texte);
        y += hStatut + ecart;
        zoneHaut_ = {{x, y}, {l, hJoueur}};
        y += hJoueur + ecart;
        const float moitie = (l - ecart) / 2.f;
        float bas = haut + hauteur - hBouton;
        bouton(Nouvelle, {x, bas}, {moitie, hBouton}, ressources_.texte(Texte::NouvellePartie));
        bouton(Menu, {x + moitie + ecart, bas}, {moitie, hBouton}, ressources_.texte(Texte::Menu));
        bas -= hBouton + ecart;
        bouton(Annuler, {x, bas}, {moitie, hBouton}, ressources_.texte(Texte::Annuler), annulationPossible());
        bouton(Retourner, {x + moitie + ecart, bas}, {moitie, hBouton}, ressources_.texte(Texte::Retourner));
        bas -= 14.f * s + hJoueur;
        zoneBas_ = {{x, bas}, {l, hJoueur}};
        bas -= ecart;
        zoneHistorique_ = {{x, y}, {l, std::max(0.f, bas - y)}};
    }
    if (ressources_.droiteAGauche()) refleter();
    defilement_ = std::clamp(defilement_, 0.f, defilementMax());

    disposerModale();
}

void EcranJeu::refleter() {
    const auto miroir = [&](sf::FloatRect& zone) {
        zone.position.x = taille_.x - zone.position.x - zone.size.x;
    };
    for (Bouton& b : boutons_)
        miroir(b.zone);
    for (sf::FloatRect* zone : {&zoneStatut_, &zoneHaut_, &zoneBas_, &zoneHistorique_})
        miroir(*zone);
    plateau_.x = taille_.x - plateau_.x - 8.f * cote_;
}

void EcranJeu::disposerModale() {
    const float s = echelle_, ecart = 10.f * s, plateau = 8.f * cote_, bloc = plateau + 2.f * cadre_;
    boutonsModale_.clear();
    const sf::Vector2f centre = plateau_ + sf::Vector2f{plateau / 2.f, plateau / 2.f};
    if (modale_ == Modale::Promotion) {
        const sf::Vector2f arrivee = centreCase(promotionVers_);
        const float sens = arrivee.y < centre.y ? 1.f : -1.f;
        for (int i = 0; i < 4; ++i)
            boutonsModale_.push_back(
                {PromoDame + i,
                 {{arrivee.x - cote_ / 2.f, arrivee.y - cote_ / 2.f + sens * i * cote_}, {cote_, cote_}},
                 ""});
    } else if (modale_ != Modale::Aucune) {
        const bool fin = modale_ == Modale::Fin;
        const sf::Vector2f dim{std::min(400.f * s, bloc), (fin ? 262.f : 188.f) * s};
        zoneModale_ = {{std::round(centre.x - dim.x / 2.f), std::round(centre.y - dim.y / 2.f)}, dim};
        const float mm = 24.f * s, lm = dim.x - 2.f * mm, demi = (lm - ecart) / 2.f;
        const float mx = zoneModale_.position.x + mm, my = zoneModale_.position.y + dim.y - mm - 44.f * s;
        const sf::Vector2f d{demi, 44.f * s};
        if (fin) {
            boutonsModale_.push_back({Rejouer,
                                      {{mx, my - 56.f * s}, {lm, 46.f * s}},
                                      ressources_.texte(Texte::Rejouer),
                                      true,
                                      false,
                                      StyleBouton::PapierPrincipal});
            boutonsModale_.push_back({VoirPlateau,
                                      {{mx, my}, d},
                                      ressources_.texte(Texte::VoirPlateau),
                                      true,
                                      false,
                                      StyleBouton::Papier});
            boutonsModale_.push_back({Menu,
                                      {{mx + demi + ecart, my}, d},
                                      ressources_.texte(Texte::Menu),
                                      true,
                                      false,
                                      StyleBouton::Papier});
        } else {
            boutonsModale_.push_back({Refuser,
                                      {{mx, my}, d},
                                      ressources_.texte(Texte::Continuer),
                                      true,
                                      false,
                                      StyleBouton::PapierPrincipal});
            boutonsModale_.push_back({Confirmer,
                                      {{mx + demi + ecart, my}, d},
                                      ressources_.texte(Texte::Abandonner),
                                      true,
                                      false,
                                      StyleBouton::Papier});
        }
        if (ressources_.droiteAGauche())
            for (Bouton& b : boutonsModale_)
                b.zone.position.x = 2.f * zoneModale_.getCenter().x - b.zone.position.x - b.zone.size.x;
    }
}

sf::Vector2f EcranJeu::centreCase(int c) const {
    const int x = retourne_ ? 7 - colonneDe(c) : colonneDe(c);
    const int y = retourne_ ? rangeeDe(c) : 7 - rangeeDe(c);
    return plateau_ + sf::Vector2f{(x + 0.5f) * cote_, (y + 0.5f) * cote_};
}

int EcranJeu::caseSous(sf::Vector2f p) const {
    const int x = static_cast<int>(std::floor((p.x - plateau_.x) / cote_));
    const int y = static_cast<int>(std::floor((p.y - plateau_.y) / cote_));
    if (!dansPlateau(x, y)) return -1;
    return retourne_ ? faireCase(7 - x, y) : faireCase(x, 7 - y);
}

Type EcranJeu::typePromotion(int action) {
    switch (action) {
        case PromoTour:
            return Type::Tour;
        case PromoFou:
            return Type::Fou;
        case PromoCavalier:
            return Type::Cavalier;
        default:
            return Type::Dame;
    }
}

bool EcranJeu::humainPeutJouer() const {
    return modale_ == Modale::Aucune && !partie_.terminee() &&
           (!config_.contreIA || partie_.position().trait() == humain_);
}

bool EcranJeu::annulationPossible() const {
    const std::size_t minimum = config_.contreIA && humain_ != depart_.trait() ? 2 : 1;
    return partie_.historique().size() >= minimum;
}

bool EcranJeu::penduleActive() const {
    return config_.minutes > 0 && !partie_.terminee() && partie_.historique().size() >= 2;
}

bool EcranJeu::destinationLegale(int vers) const {
    return selection_ >= 0 &&
           std::any_of(partie_.coupsLegaux().begin(), partie_.coupsLegaux().end(),
                       [&](const Coup& c) { return c.de == selection_ && c.vers == vers; });
}

void EcranJeu::appuyerPlateau(sf::Vector2f point) {
    if (!humainPeutJouer()) return;
    const int c = caseSous(point);
    if (c < 0) {
        selection_ = -1;
        return;
    }
    const Piece p = partie_.position().piece(c);
    if (!p.vide() && p.couleur == partie_.position().trait()) {
        dejaSelectionnee_ = selection_ == c;
        selection_ = c;
        pieceTenue_ = true;
        glisse_ = false;
        pointPresse_ = point;
    } else if (destinationLegale(c)) {
        tenter(c, true);
    } else {
        selection_ = -1;
    }
}

void EcranJeu::relacherPlateau(sf::Vector2f point) {
    if (!pieceTenue_) return;
    const bool glissait = glisse_;
    pieceTenue_ = glisse_ = false;
    const int c = caseSous(point);
    if (glissait) {
        if (c >= 0 && c != selection_ && humainPeutJouer() && destinationLegale(c)) tenter(c, false);
    } else if (dejaSelectionnee_) {
        selection_ = -1;
    }
}

void EcranJeu::tenter(int vers, bool anime) {
    for (const Coup& c : partie_.coupsLegaux()) {
        if (c.de != selection_ || c.vers != vers) continue;
        if (c.promotion != Type::Vide) {
            promotionDe_ = c.de;
            promotionVers_ = c.vers;
            modale_ = Modale::Promotion;
            disposer();
        } else {
            jouer(c, anime);
        }
        return;
    }
}

void EcranJeu::jouer(Coup coup, bool anime) {
    const auto avant = temps_;
    const bool pendule = penduleActive();
    if (!partie_.jouer(coup)) return;
    tempsAvant_.push_back(avant);
    const CoupJoue& j = partie_.historique().back();
    if (pendule) temps_[indice(j.piece.couleur)] += config_.increment;

    animations_.clear();
    if (anime) animations_.push_back({j.piece, coup.de, coup.vers, j.capturee, j.caseCapture});
    if (j.roque) animerTour(j.piece.couleur, tourDuRoque(coup));
    ressources_.jouer(partie_.terminee()   ? Son::Fin
                      : j.echec            ? Son::Echec
                      : !j.capturee.vide() ? Son::Capture
                                           : Son::Deplacement);
    apresChangement();
}

void EcranJeu::jouerCoupIA(Coup coup) {
    const Modale enCours = modale_;
    jouer(coup, true);
    if (config_.minutes == 0 || config_.minutes >= 3)
        for (Animation& a : animations_)
            a.duree = kAnimationIA;
    if (!partie_.terminee() && enCours == Modale::Confirmation) modale_ = enCours;
    disposer();
}

void EcranJeu::animerTour(Couleur couleur, Coup deplacement) {
    animations_.push_back({{Type::Tour, couleur}, deplacement.de, deplacement.vers, {}, 0});
}

void EcranJeu::annuler() {
    if (!annulationPossible()) return;
    arreterIA();
    do {
        const CoupJoue j = partie_.historique().back();
        temps_ = tempsAvant_.back();
        tempsAvant_.pop_back();
        partie_.annuler();
        animations_.clear();
        animations_.push_back({j.piece, j.coup.vers, j.coup.de, {}, 0});
        if (j.roque) {
            const Coup tour = tourDuRoque(j.coup);
            animerTour(j.piece.couleur, {tour.vers, tour.de});
        }
    } while (config_.contreIA && partie_.position().trait() != humain_ && !partie_.historique().empty());
    modale_ = Modale::Aucune;
    ressources_.jouer(Son::Deplacement);
    apresChangement();
}

void EcranJeu::apresChangement() {
    selection_ = -1;
    pieceTenue_ = glisse_ = false;
    if (partie_.terminee()) modale_ = Modale::Fin;
    disposer();
    defilement_ = defilementMax();
    if (config_.contreIA && !partie_.terminee() && partie_.position().trait() != humain_) lancerIA();
}

void EcranJeu::lancerIA() {
    arreterIA();
    arret_ = false;
    dureeReflexion_ = 0.f;
    delaiReflexion_ = delaiReflexion(
        {config_.minutes, config_.increment, temps_[indice(adverse(humain_))],
         static_cast<int>(partie_.historique().size()), static_cast<int>(partie_.coupsLegaux().size())},
        alea_);
    const int tempsMax = config_.minutes
                             ? std::clamp(static_cast<int>(delaiReflexion_ * 1000.0), 10, kTempsCalculMax)
                             : kTempsCalculMax;
    reflexion_ = std::async(std::launch::async,
                            [this, positions = partie_.positions(), niveau = config_.niveau, tempsMax] {
                                return ia_.chercher(positions, niveau, arret_, tempsMax);
                            });
}

void EcranJeu::arreterIA() {
    if (!reflexion_.valid()) return;
    arret_ = true;
    reflexion_.get();
}

EcranJeu::Demande EcranJeu::demander(int action) {
    if (partie_.terminee() || partie_.historique().empty()) {
        if (action == Menu) return Demande::Menu;
        nouvellePartie();
        return Demande::Rien;
    }
    actionAConfirmer_ = action;
    modale_ = Modale::Confirmation;
    selection_ = -1;
    pieceTenue_ = glisse_ = false;
    disposer();
    return Demande::Rien;
}

EcranJeu::Demande EcranJeu::executer(int action) {
    switch (action) {
        case Annuler:
            annuler();
            break;
        case Retourner:
            retourne_ = !retourne_;
            pieceTenue_ = glisse_ = false;
            break;
        case BasculerSon:
            ressources_.basculerMuet();
            break;
        case Nouvelle:
        case Menu:
            return demander(action);
        case Refuser:
        case VoirPlateau:
            modale_ = Modale::Aucune;
            selection_ = -1;
            break;
        case Rejouer:
            nouvellePartie();
            break;
        case Confirmer:
            if (actionAConfirmer_ == Menu) return Demande::Menu;
            nouvellePartie();
            break;
        case PromoDame:
        case PromoTour:
        case PromoFou:
        case PromoCavalier:
            modale_ = Modale::Aucune;
            jouer({static_cast<std::int8_t>(promotionDe_), static_cast<std::int8_t>(promotionVers_),
                   typePromotion(action)},
                  true);
            break;
        default:
            break;
    }
    disposer();
    return Demande::Rien;
}

EcranJeu::Demande EcranJeu::traiter(const sf::Event& e) {
    const bool panneauActif = modale_ == Modale::Aucune || modale_ == Modale::Fin;
    auto boutonIci = [&]() -> const Bouton* {
        const Bouton* b = boutonSous(boutonsModale_, souris_);
        return b || !panneauActif ? b : boutonSous(boutons_, souris_);
    };

    if (const auto* m = e.getIf<sf::Event::MouseMoved>()) {
        souris_ = sf::Vector2f(m->position);
        if (pieceTenue_ && !glisse_) glisse_ = (souris_ - pointPresse_).length() > 5.f * echelle_;
    } else if (const auto* m = e.getIf<sf::Event::MouseButtonPressed>();
               m && m->button == sf::Mouse::Button::Left) {
        souris_ = sf::Vector2f(m->position);
        const Bouton* b = boutonIci();
        presse_ = b ? b->action : 0;
        if (b) return Demande::Rien;
        if (modale_ == Modale::Promotion) {
            modale_ = Modale::Aucune;
            selection_ = -1;
            disposer();
        } else {
            appuyerPlateau(souris_);
        }
    } else if (const auto* m = e.getIf<sf::Event::MouseButtonReleased>();
               m && m->button == sf::Mouse::Button::Left) {
        souris_ = sf::Vector2f(m->position);
        const int presse = std::exchange(presse_, 0);
        const Bouton* b = boutonIci();
        if (presse && b && b->action == presse) return executer(presse);
        relacherPlateau(souris_);
    } else if (const auto* m = e.getIf<sf::Event::MouseWheelScrolled>()) {
        if (zoneHistorique_.contains(sf::Vector2f(m->position)))
            defilement_ = std::clamp(defilement_ - m->delta * 24.f * echelle_, 0.f, defilementMax());
    } else if (const auto* k = e.getIf<sf::Event::KeyPressed>()) {
        using Touche = sf::Keyboard::Key;
        if (k->code == Touche::M) return executer(BasculerSon);
        if (k->code == Touche::Escape) {
            if (modale_ != Modale::Aucune) return executer(Refuser);
            if (selection_ < 0) return demander(Menu);
            selection_ = -1;
            pieceTenue_ = glisse_ = false;
        } else if (panneauActif) {
            if (k->code == Touche::U || k->code == Touche::Backspace) return executer(Annuler);
            if (k->code == Touche::F) return executer(Retourner);
            if (k->code == Touche::N) return executer(Nouvelle);
        }
    } else if (e.is<sf::Event::FocusLost>()) {
        pieceTenue_ = glisse_ = false;
    }
    return Demande::Rien;
}

void EcranJeu::mettreAJour(float dt) {
    for (Animation& a : animations_)
        a.avancement += dt / a.duree;
    std::erase_if(animations_, [](const Animation& a) { return a.avancement >= 1.f; });

    if (penduleActive()) {
        const Couleur c = partie_.position().trait();
        temps_[indice(c)] -= dt;
        if (temps_[indice(c)] <= 0.0) {
            temps_[indice(c)] = 0.0;
            arreterIA();
            partie_.tempsEcoule(c);
            ressources_.jouer(Son::Fin);
            apresChangement();
        }
    }

    if (reflexion_.valid()) {
        dureeReflexion_ += dt;
        if (dureeReflexion_ >= delaiReflexion_ &&
            reflexion_.wait_for(std::chrono::seconds(0)) == std::future_status::ready)
            jouerCoupIA(reflexion_.get().coup);
    }
}
