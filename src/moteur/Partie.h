#pragma once
#include "Position.h"

namespace echecs {

enum class Etat { EnCours, Mat, Pat, Repetition, MaterielInsuffisant, Temps, TempsNulle };

struct CoupJoue {
    Coup coup;
    Piece piece;
    Piece capturee;
    int caseCapture = -1;
    bool roque = false;
    bool echec = false;
    std::string notation;
};

class Partie {
public:
    explicit Partie(const Position& depart = Position());

    const Position& position() const { return positions_.back(); }
    const std::vector<Position>& positions() const { return positions_; }
    const std::vector<CoupJoue>& historique() const { return historique_; }
    const std::vector<Coup>& coupsLegaux() const { return legaux_; }

    bool jouer(Coup c);
    bool annuler();
    void tempsEcoule(Couleur perdant);

    Etat etat() const { return etat_; }
    bool terminee() const { return etat_ != Etat::EnCours; }
    std::optional<Couleur> gagnant() const { return gagnant_; }

private:
    void actualiser();
    std::string noter(Coup c) const;

    std::vector<Position> positions_;
    std::vector<CoupJoue> historique_;
    std::vector<Coup> legaux_;
    Etat etat_ = Etat::EnCours;
    std::optional<Couleur> gagnant_;
};

}
