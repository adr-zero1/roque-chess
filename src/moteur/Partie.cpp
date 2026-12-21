#include "Partie.h"
#include <algorithm>

namespace echecs {

Partie::Partie(const Position& depart) : positions_{depart} {
    actualiser();
}

bool Partie::jouer(Coup c) {
    if (terminee() || std::find(legaux_.begin(), legaux_.end(), c) == legaux_.end()) return false;
    const Position& avant = position();
    CoupJoue joue{c,     avant.piece(c.de), avant.pieceCapturee(c), avant.caseCapture(c), avant.estRoque(c),
                  false, noter(c)};
    Position apres = avant;
    apres.jouer(c);
    positions_.push_back(apres);
    actualiser();
    joue.echec = apres.enEchec();
    if (joue.echec) joue.notation += etat_ == Etat::Mat ? "#" : "+";
    historique_.push_back(std::move(joue));
    return true;
}

bool Partie::annuler() {
    if (historique_.empty()) return false;
    historique_.pop_back();
    positions_.pop_back();
    actualiser();
    return true;
}

void Partie::tempsEcoule(Couleur perdant) {
    if (terminee()) return;
    bool roiSeul = true;
    for (int c = 0; c < 64; ++c) {
        const Piece p = position().piece(c);
        if (!p.vide() && p.couleur != perdant && p.type != Type::Roi) roiSeul = false;
    }
    etat_ = roiSeul ? Etat::TempsNulle : Etat::Temps;
    if (!roiSeul) gagnant_ = adverse(perdant);
}

void Partie::actualiser() {
    etat_ = Etat::EnCours;
    gagnant_.reset();
    legaux_ = position().coupsLegaux();
    if (legaux_.empty()) {
        etat_ = position().enEchec() ? Etat::Mat : Etat::Pat;
        if (etat_ == Etat::Mat) gagnant_ = adverse(position().trait());
    } else if (position().materielInsuffisant()) {
        etat_ = Etat::MaterielInsuffisant;
    } else {
        const auto fois = std::count_if(positions_.begin(), positions_.end(),
                                        [&](const Position& p) { return p.cle() == position().cle(); });
        if (fois >= 3) etat_ = Etat::Repetition;
    }
}

std::string Partie::noter(Coup c) const {
    const Position& p = position();
    if (p.estRoque(c)) return c.vers > c.de ? "O-O" : "O-O-O";
    static const char* const lettres[] = {"", "", "C", "F", "T", "D", "R"};
    const Piece piece = p.piece(c.de);
    const bool prise = !p.pieceCapturee(c).vide();
    std::string s = lettres[indice(piece.type)];
    if (piece.type == Type::Pion) {
        if (prise) s += nomCase(c.de)[0];
    } else {
        bool autre = false, memeColonne = false, memeRangee = false;
        for (const Coup& a : legaux_) {
            if (a.vers != c.vers || a.de == c.de || !(p.piece(a.de) == piece)) continue;
            autre = true;
            memeColonne |= colonneDe(a.de) == colonneDe(c.de);
            memeRangee |= rangeeDe(a.de) == rangeeDe(c.de);
        }
        if (autre) {
            if (!memeColonne)
                s += nomCase(c.de)[0];
            else if (!memeRangee)
                s += nomCase(c.de)[1];
            else
                s += nomCase(c.de);
        }
    }
    if (prise) s += "x";
    s += nomCase(c.vers);
    if (c.promotion != Type::Vide) s += std::string("=") + lettres[indice(c.promotion)];
    return s;
}

}
