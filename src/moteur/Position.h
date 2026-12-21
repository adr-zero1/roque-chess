#pragma once
#include "Types.h"
#include <optional>
#include <vector>

namespace echecs {

class Position {
public:
    Position();
    static std::optional<Position> depuisFen(const std::string& fen);

    Piece piece(int c) const { return cases_[c]; }
    Couleur trait() const { return trait_; }
    int roi(Couleur c) const { return roi_[indice(c)]; }
    int caseEnPassant() const { return enPassant_; }
    std::uint64_t cle() const { return cle_; }

    bool estAttaquee(int c, Couleur par) const;
    bool enEchec() const { return estAttaquee(roi(trait_), adverse(trait_)); }

    void genererPseudo(ListeCoups& liste, bool capturesSeules = false) const;
    std::vector<Coup> coupsLegaux() const;
    bool aUnCoupLegal() const;

    void jouer(Coup c);
    int caseCapture(Coup c) const;
    Piece pieceCapturee(Coup c) const { return cases_[caseCapture(c)]; }
    bool estRoque(Coup c) const;
    bool materielInsuffisant() const;

private:
    struct Vierge {};
    explicit Position(Vierge) {}
    enum DroitRoque { PetitBlanc = 1, GrandBlanc = 2, PetitNoir = 4, GrandNoir = 8 };

    void poser(int c, Piece p);
    void retirer(int c);
    bool laisseRoiEnEchec(Coup c) const;
    bool priseEnPassantPossible(int cible) const;
    void definirEnPassant(int cible);
    void definirRoques(int droits);

    std::array<Piece, 64> cases_{};
    std::array<int, 2> roi_{-1, -1};
    std::uint64_t cle_ = 0;
    int enPassant_ = -1;
    int roques_ = 0;
    Couleur trait_ = Couleur::Blanc;
};

}
