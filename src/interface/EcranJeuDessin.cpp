#include "EcranJeu.h"
#include <algorithm>
#include <cmath>
#include <cstdio>

using namespace echecs;

namespace {
constexpr int kValeur[7] = {0, 1, 3, 3, 5, 9, 0};

std::string nomCouleur(Couleur c) {
    return c == Couleur::Blanc ? "Blancs" : "Noirs";
}

std::string formatTemps(double secondes) {
    char texte[16];
    if (secondes < 10.0) {
        const int dixiemes = static_cast<int>(std::max(0.0, secondes) * 10.0);
        std::snprintf(texte, sizeof texte, "0:%02d.%d", dixiemes / 10, dixiemes % 10);
    } else {
        const int total = static_cast<int>(std::ceil(secondes));
        std::snprintf(texte, sizeof texte, "%d:%02d", total / 60, total % 60);
    }
    return texte;
}
}

void EcranJeu::dessiner(sf::RenderTarget& cible) const {
    dessinerPlateau(cible);
    dessinerPanneau(cible);
    dessinerModale(cible);
}

void EcranJeu::dessinerPlateau(sf::RenderTarget& cible) const {
    const Position& p = partie_.position();
    const float plateau = 8.f * cote_, taillePiece = cote_ * 0.92f;
    constexpr float kOmbre = 0.05f;
    ressources_.dessinerCadre(
        cible, {plateau_ - sf::Vector2f{cadre_, cadre_}, {plateau + 2.f * cadre_, plateau + 2.f * cadre_}},
        cadre_);

    const auto coin = [&](int c) { return centreCase(c) - sf::Vector2f{cote_ / 2.f, cote_ / 2.f}; };
    sf::RectangleShape carre({cote_, cote_});
    const auto teinter = [&](int c, sf::Color couleur) {
        carre.setPosition(coin(c));
        carre.setFillColor(couleur);
        cible.draw(carre);
    };
    for (int c = 0; c < 64; ++c)
        ressources_.dessinerCase(cible, c, coin(c), cote_);
    if (!partie_.historique().empty()) {
        const Coup d = partie_.historique().back().coup;
        teinter(d.de, {190, 196, 62, 105});
        teinter(d.vers, {190, 196, 62, 135});
    }
    if (selection_ >= 0) teinter(selection_, {82, 158, 92, 190});
    if (p.enEchec()) {
        const sf::Vector2f centre = centreCase(p.roi(p.trait()));
        teinter(p.roi(p.trait()), {206, 48, 34, 110});
        sf::VertexArray halo(sf::PrimitiveType::TriangleFan, 50);
        halo[0] = {centre, {224, 40, 28, 255}, {}};
        for (int i = 0; i <= 48; ++i) {
            const float a = i * 6.2831853f / 48.f;
            halo[i + 1] = {
                centre + sf::Vector2f{std::cos(a), std::sin(a)} * cote_ * 0.5f, {224, 40, 28, 40}, {}};
        }
        cible.draw(halo);
    }

    const float tailleCoord = std::max(9.f, cadre_ * 0.46f);
    for (int i = 0; i < 8; ++i) {
        const std::string lettre(1, static_cast<char>('a' + (retourne_ ? 7 - i : i)));
        const std::string chiffre(1, static_cast<char>('1' + (retourne_ ? i : 7 - i)));
        const float d = (i + 0.5f) * cote_, bord = cadre_ * 0.53f;
        const sf::Color couleur{226, 194, 140};
        dessinerTexte(cible, ressources_.grasse(), chiffre, tailleCoord, {plateau_.x - bord, plateau_.y + d},
                      couleur, Aligne::Centre);
        dessinerTexte(cible, ressources_.grasse(), lettre, tailleCoord,
                      {plateau_.x + d, plateau_.y + plateau + bord}, couleur, Aligne::Centre);
    }

    const bool promotion = modale_ == Modale::Promotion;
    for (int c = 0; c < 64; ++c) {
        const bool bouge = std::any_of(animations_.begin(), animations_.end(),
                                       [&](const Animation& a) { return a.vers == c; });
        if (bouge || (promotion && c == promotionDe_)) continue;
        const bool tenue = glisse_ && c == selection_;
        ressources_.dessinerPiece(cible, p.piece(c), centreCase(c), taillePiece, tenue ? 60 : 255,
                                  tenue ? 0.f : kOmbre);
    }

    if (selection_ >= 0 && modale_ == Modale::Aucune) {
        const int survolee = caseSous(souris_);
        for (int c = 0; c < 64; ++c) {
            if (!destinationLegale(c)) continue;
            const Coup coup{static_cast<std::int8_t>(selection_), static_cast<std::int8_t>(c)};
            const bool prise = !p.pieceCapturee(coup).vide();
            if (c == survolee) teinter(c, {82, 158, 92, 110});
            const float rayon = prise ? cote_ * 0.41f : cote_ * 0.145f;
            sf::CircleShape rond(rayon, 48);
            rond.setOrigin({rayon, rayon});
            rond.setPosition(centreCase(c));
            const sf::Color couleur{22, 62, 44, 175};
            rond.setFillColor(prise ? sf::Color::Transparent : couleur);
            rond.setOutlineColor(couleur);
            rond.setOutlineThickness(prise ? cote_ * 0.07f : 0.f);
            cible.draw(rond);
        }
    }

    for (const Animation& a : animations_) {
        const float t = std::min(a.avancement, 1.f), doux = t * t * (3.f - 2.f * t);
        if (!a.capturee.vide())
            ressources_.dessinerPiece(cible, a.capturee, centreCase(a.caseCapture), taillePiece,
                                      static_cast<std::uint8_t>(255.f * (1.f - t)), kOmbre);
        const sf::Vector2f de = centreCase(a.de), vers = centreCase(a.vers);
        ressources_.dessinerPiece(cible, a.piece, de + (vers - de) * doux, taillePiece, 255,
                                  kOmbre + 0.06f * std::sin(3.1416f * t));
    }
    if (glisse_ && selection_ >= 0)
        ressources_.dessinerPiece(cible, p.piece(selection_), souris_, cote_ * 1.08f, 255, 0.12f);
}

std::string EcranJeu::nomJoueur(Couleur c) const {
    if (!config_.contreIA) return nomCouleur(c);
    if (c == humain_) return "Vous";
    static const char* const niveaux[] = {"facile", "moyen", "difficile"};
    return std::string("Ordinateur (") + niveaux[static_cast<int>(config_.niveau)] + ")";
}

std::string EcranJeu::statut() const {
    const Couleur c = partie_.position().trait();
    if (partie_.terminee())
        return partie_.gagnant() ? "Les " + nomCouleur(*partie_.gagnant()) + " gagnent" : "Partie nulle";
    if (reflexion_.valid()) return "L'ordinateur joue…";
    const bool echec = partie_.position().enEchec();
    if (config_.contreIA) return echec ? "Échec ! À vous" : "À vous de jouer";
    return (echec ? "Échec aux " : "Trait aux ") + nomCouleur(c);
}

void EcranJeu::dessinerPanneau(sf::RenderTarget& cible) const {
    const bool echec = !partie_.terminee() && partie_.position().enEchec();
    dessinerTexte(cible, ressources_.titre(), statut(), 23.f * echelle_,
                  {zoneStatut_.position.x, zoneStatut_.getCenter().y}, echec ? theme::alerte : theme::ivoire,
                  Aligne::Gauche, zoneStatut_.size.x);
    dessinerJoueur(cible, retourne_ ? Couleur::Blanc : Couleur::Noir, zoneHaut_);
    dessinerJoueur(cible, retourne_ ? Couleur::Noir : Couleur::Blanc, zoneBas_);
    dessinerHistorique(cible);
    for (const Bouton& b : boutons_)
        dessinerBouton(cible, b.style == StyleBouton::Texte ? ressources_.normale() : ressources_.grasse(), b,
                       15.f * echelle_, echelle_, souris_);
}

void EcranJeu::dessinerJoueur(sf::RenderTarget& cible, Couleur c, const sf::FloatRect& zone) const {
    const float s = echelle_;
    const bool actif = !partie_.terminee() && partie_.position().trait() == c;
    dessinerRect(cible, zone, 8.f * s, actif ? sf::Color(255, 255, 255, 30) : sf::Color(5, 14, 11, 70));
    const float x = zone.position.x + 14.f * s, y = zone.position.y + 21.f * s, rayon = 7.5f * s;
    sf::CircleShape pion(rayon, 36);
    pion.setPosition({x, y - rayon});
    pion.setFillColor(c == Couleur::Blanc ? theme::ivoire : sf::Color(26, 19, 17));
    pion.setOutlineThickness(std::max(1.f, 2.f * s));
    pion.setOutlineColor(actif ? theme::laiton : sf::Color(168, 184, 170, 110));
    cible.draw(pion);

    const float largeurTemps = config_.minutes ? 92.f * s : 0.f;
    dessinerTexte(cible, ressources_.grasse(), nomJoueur(c), 16.f * s, {x + 26.f * s, y},
                  actif ? theme::ivoire : theme::ivoireDoux, Aligne::Gauche,
                  zone.size.x - 52.f * s - largeurTemps);
    if (config_.minutes) {
        const double t = temps_[indice(c)], seuil = std::min(20.0, config_.minutes * 12.0);
        dessinerTexte(cible, ressources_.grasse(), formatTemps(t), 25.f * s,
                      {zone.position.x + zone.size.x - 14.f * s, y},
                      t < seuil ? theme::alerte
                      : actif   ? theme::laitonClair
                                : theme::ivoireDoux,
                      Aligne::Droite);
    }

    std::vector<Piece> prises;
    for (const CoupJoue& j : partie_.historique())
        if (!j.capturee.vide() && j.capturee.couleur != c) prises.push_back(j.capturee);
    std::stable_sort(prises.begin(), prises.end(), [](Piece a, Piece b) { return a.type > b.type; });
    int avantage = 0;
    for (int i = 0; i < 64; ++i) {
        const Piece p = partie_.position().piece(i);
        if (!p.vide()) avantage += (p.couleur == c ? 1 : -1) * kValeur[indice(p.type)];
    }
    float px = x;
    const float py = zone.position.y + 47.f * s;
    if (!prises.empty()) {
        const float pas = std::min(16.f * s, (zone.size.x - 84.f * s) / prises.size());
        dessinerRect(cible, {{x - 5.f * s, py - 13.f * s}, {pas * (prises.size() - 1) + 32.f * s, 26.f * s}},
                     5.f * s, {150, 172, 152});
        px += 11.f * s;
        for (const Piece& p : prises) {
            ressources_.dessinerPiece(cible, p, {px, py}, 24.f * s);
            px += pas;
        }
        px += 8.f * s;
    }
    if (avantage > 0)
        dessinerTexte(cible, ressources_.grasse(), "+" + std::to_string(avantage), 14.f * s, {px, py},
                      theme::laitonClair);
}

float EcranJeu::defilementMax() const {
    const float lignes =
        static_cast<float>((partie_.historique().size() + (depart_.trait() == Couleur::Noir) + 1) / 2);
    const float cache = lignes * hauteurLigne() + 2.f * echelle_ - (zoneHistorique_.size.y - hauteurEntete());
    return std::max(0.f, std::ceil(cache / hauteurLigne()) * hauteurLigne());
}

void EcranJeu::dessinerHistorique(sf::RenderTarget& cible) const {
    const sf::FloatRect& z = zoneHistorique_;
    const float s = echelle_, entete = hauteurEntete(), h = hauteurLigne();
    if (z.size.y < entete + h) return;
    dessinerOmbre(cible, z, 3.f * s, 12.f * s);
    dessinerRect(cible, z, 3.f * s, theme::papier);

    const float x = z.position.x, colonnes[2] = {x + 0.17f * z.size.x, x + 0.58f * z.size.x};
    sf::RectangleShape trait;
    const auto tracer = [&](sf::Vector2f position, sf::Vector2f dimension, sf::Color couleur) {
        trait.setPosition({std::round(position.x), std::round(position.y)});
        trait.setSize(dimension);
        trait.setFillColor(couleur);
        cible.draw(trait);
    };
    const float fin = std::max(1.f, std::round(s));
    const float yEntete = z.position.y + entete;
    dessinerTexte(cible, ressources_.normale(), "Blancs", 14.f * s,
                  {colonnes[0], z.position.y + entete * 0.54f}, theme::encreDouce);
    dessinerTexte(cible, ressources_.normale(), "Noirs", 14.f * s,
                  {colonnes[1], z.position.y + entete * 0.54f}, theme::encreDouce);

    const sf::View vueAvant = cible.getView();
    const sf::Vector2f debut{std::round(x), std::round(yEntete)};
    const sf::FloatRect visible{debut, {std::floor(z.size.x), std::floor(z.size.y - entete - 2.f * s)}};
    cible.setView(vuePixels(cible, taille_, visible));
    const float decalageLignes = std::fmod(defilement_, h);
    for (float y = yEntete + h - decalageLignes; y < z.position.y + z.size.y; y += h)
        tracer({x + 12.f * s, y}, {z.size.x - 24.f * s, fin}, {38, 43, 38, 26});

    const auto& coups = partie_.historique();
    const std::size_t decalage = depart_.trait() == Couleur::Noir ? 1 : 0;
    for (std::size_t i = 0; i < coups.size(); ++i) {
        const std::size_t rang = i + decalage;
        const float y = yEntete + (rang / 2 + 0.5f) * h - defilement_;
        if (y < z.position.y - h || y > z.position.y + z.size.y + h) continue;
        if (rang % 2 == 0 || i == 0)
            dessinerTexte(cible, ressources_.normale(), std::to_string(rang / 2 + 1), 14.f * s,
                          {x + 0.12f * z.size.x, y}, theme::encreDouce, Aligne::Droite);
        const float cx = colonnes[rang % 2];
        if (i + 1 == coups.size())
            dessinerRect(cible, {{cx - 8.f * s, y - 11.f * s}, {0.34f * z.size.x, 22.f * s}}, 3.f * s,
                         {216, 170, 88, 130});
        dessinerTexte(cible, ressources_.grasse(), coups[i].notation, 15.5f * s, {cx, y}, theme::encre);
    }
    cible.setView(vueAvant);
    tracer({x + 12.f * s, yEntete - fin}, {z.size.x - 24.f * s, fin * 1.5f}, {38, 43, 38, 130});

    if (const float max = defilementMax(); max > 0.f) {
        const float hauteur = z.size.y - entete - 12.f * s, contenu = max + z.size.y - entete;
        const float barre = std::max(18.f * s, hauteur * (z.size.y - entete) / contenu);
        dessinerRect(cible,
                     {{x + z.size.x - 8.f * s, yEntete + 6.f * s + (hauteur - barre) * defilement_ / max},
                      {4.f * s, barre}},
                     2.f * s, {38, 43, 38, 90});
    }
}

void EcranJeu::dessinerModale(sf::RenderTarget& cible) const {
    if (modale_ == Modale::Aucune || (modale_ == Modale::Fin && !animations_.empty())) return;
    const float s = echelle_;
    sf::RectangleShape voile({8.f * cote_, 8.f * cote_});
    voile.setPosition(plateau_);
    voile.setFillColor({12, 16, 12, 110});
    cible.draw(voile);

    if (modale_ == Modale::Promotion) {
        const Couleur c = partie_.position().trait();
        const sf::Vector2f a = boutonsModale_.front().zone.position, z = boutonsModale_.back().zone.position;
        const sf::FloatRect colonne{{a.x, std::min(a.y, z.y)}, {cote_, 4.f * cote_}};
        dessinerOmbre(cible, colonne, 4.f * s, 16.f * s);
        dessinerRect(cible, colonne, 4.f * s, theme::papier);
        for (const Bouton& b : boutonsModale_) {
            const bool survol = b.zone.contains(souris_);
            if (survol) dessinerRect(cible, b.zone, 4.f * s, {216, 170, 88, 170});
            ressources_.dessinerPiece(cible, {typePromotion(b.action), c}, b.zone.getCenter(),
                                      cote_ * (survol ? 0.94f : 0.84f), 255, 0.04f);
        }
        return;
    }

    dessinerOmbre(cible, zoneModale_, 6.f * s, 26.f * s);
    dessinerRect(cible, zoneModale_, 6.f * s, theme::papier);
    std::string titre, detail;
    if (modale_ == Modale::Confirmation) {
        titre = "Abandonner la partie ?";
        detail = "La partie en cours sera perdue.";
    } else {
        const auto g = partie_.gagnant();
        if (!g)
            titre = "Partie nulle";
        else if (config_.contreIA)
            titre = *g == humain_ ? "Vous avez gagné !" : "L'ordinateur gagne";
        else
            titre = "Les " + nomCouleur(*g) + " gagnent !";
        switch (partie_.etat()) {
            case Etat::Mat:
                detail = "Échec et mat";
                break;
            case Etat::Pat:
                detail = "Pat : aucun coup légal";
                break;
            case Etat::Repetition:
                detail = "Triple répétition de la position";
                break;
            case Etat::MaterielInsuffisant:
                detail = "Matériel insuffisant pour mater";
                break;
            case Etat::Temps:
                detail = "Temps écoulé";
                break;
            case Etat::TempsNulle:
                detail = "Temps écoulé, mais il ne reste qu'un roi en face";
                break;
            case Etat::EnCours:
                break;
        }
    }
    const float cx = zoneModale_.getCenter().x, y = zoneModale_.position.y, l = zoneModale_.size.x - 32.f * s;
    const bool fin = modale_ == Modale::Fin;
    dessinerTexte(cible, ressources_.titre(), titre, (fin ? 32.f : 25.f) * s,
                  {cx, y + (fin ? 54.f : 44.f) * s}, theme::encre, Aligne::Centre, l);
    dessinerTexte(cible, ressources_.normale(), detail, 16.f * s, {cx, y + (fin ? 95.f : 82.f) * s},
                  theme::encreDouce, Aligne::Centre, l);
    for (const Bouton& b : boutonsModale_)
        dessinerBouton(cible, ressources_.grasse(), b, 16.f * s, s, souris_);
}
