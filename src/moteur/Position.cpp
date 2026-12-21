#include "Position.h"
#include <cctype>
#include <cstdlib>
#include <random>
#include <sstream>

namespace echecs {
namespace {

constexpr int kCavalier[8][2] = {{1, 2}, {2, 1}, {2, -1}, {1, -2}, {-1, -2}, {-2, -1}, {-2, 1}, {-1, 2}};
constexpr int kDirections[8][2] = {{1, 0}, {-1, 0}, {0, 1}, {0, -1}, {1, 1}, {1, -1}, {-1, 1}, {-1, -1}};
constexpr Type kPromotions[4] = {Type::Dame, Type::Tour, Type::Fou, Type::Cavalier};

struct Zobrist {
    std::uint64_t piece[2][7][64];
    std::uint64_t roque[16];
    std::uint64_t enPassant[64];
    std::uint64_t traitNoir;
    Zobrist() {
        std::mt19937_64 alea(0x9E3779B97F4A7C15ULL);
        for (auto& couleur : piece)
            for (auto& type : couleur)
                for (auto& valeur : type)
                    valeur = alea();
        for (auto& valeur : roque)
            valeur = alea();
        for (auto& valeur : enPassant)
            valeur = alea();
        traitNoir = alea();
    }
};
const Zobrist& zobrist() {
    static const Zobrist z;
    return z;
}

constexpr int sensPion(Couleur c) {
    return c == Couleur::Blanc ? 1 : -1;
}

}

Position::Position() {
    *this = *depuisFen("rnbqkbnr/pppppppp/8/8/8/8/PPPPPPPP/RNBQKBNR w KQkq - 0 1");
}

void Position::poser(int c, Piece p) {
    cases_[c] = p;
    cle_ ^= zobrist().piece[indice(p.couleur)][indice(p.type)][c];
    if (p.type == Type::Roi) roi_[indice(p.couleur)] = c;
}

void Position::retirer(int c) {
    const Piece p = cases_[c];
    if (p.vide()) return;
    cle_ ^= zobrist().piece[indice(p.couleur)][indice(p.type)][c];
    cases_[c] = {};
}

void Position::definirEnPassant(int cible) {
    if (enPassant_ >= 0) cle_ ^= zobrist().enPassant[enPassant_];
    enPassant_ = cible;
    if (enPassant_ >= 0) cle_ ^= zobrist().enPassant[enPassant_];
}

void Position::definirRoques(int droits) {
    cle_ ^= zobrist().roque[roques_] ^ zobrist().roque[droits];
    roques_ = droits;
}

std::optional<Position> Position::depuisFen(const std::string& fen) {
    std::istringstream flux(fen);
    std::string plateau, trait, roques, enPassant;
    if (!(flux >> plateau >> trait >> roques >> enPassant)) return std::nullopt;

    Position p{Vierge{}};
    int colonne = 0, rangee = 7;
    int rois[2] = {0, 0};
    for (char ch : plateau) {
        if (ch == '/') {
            if (colonne != 8 || rangee == 0) return std::nullopt;
            colonne = 0;
            --rangee;
        } else if (ch >= '1' && ch <= '8') {
            colonne += ch - '0';
            if (colonne > 8) return std::nullopt;
        } else {
            static const std::string lettres = "pnbrqk";
            const auto type = lettres.find(static_cast<char>(std::tolower(static_cast<unsigned char>(ch))));
            if (type == std::string::npos || colonne > 7) return std::nullopt;
            const Couleur couleur =
                std::isupper(static_cast<unsigned char>(ch)) ? Couleur::Blanc : Couleur::Noir;
            const Piece piece{static_cast<Type>(type + 1), couleur};
            if (piece.type == Type::Pion && (rangee == 0 || rangee == 7)) return std::nullopt;
            if (piece.type == Type::Roi) ++rois[indice(couleur)];
            p.poser(faireCase(colonne++, rangee), piece);
        }
    }
    if (rangee != 0 || colonne != 8 || rois[0] != 1 || rois[1] != 1) return std::nullopt;

    if (trait != "w" && trait != "b") return std::nullopt;
    if (trait == "b") {
        p.trait_ = Couleur::Noir;
        p.cle_ ^= zobrist().traitNoir;
    }

    int droits = 0;
    auto droit = [&](char lettre, int bit, int caseRoi, int caseTour, Couleur c) {
        if (roques.find(lettre) != std::string::npos && p.piece(caseRoi).est(Type::Roi, c) &&
            p.piece(caseTour).est(Type::Tour, c))
            droits |= bit;
    };
    droit('K', PetitBlanc, 4, 7, Couleur::Blanc);
    droit('Q', GrandBlanc, 4, 0, Couleur::Blanc);
    droit('k', PetitNoir, 60, 63, Couleur::Noir);
    droit('q', GrandNoir, 60, 56, Couleur::Noir);
    p.definirRoques(droits);

    if (enPassant.size() == 2 && enPassant[0] >= 'a' && enPassant[0] <= 'h' &&
        enPassant[1] == (p.trait_ == Couleur::Blanc ? '6' : '3')) {
        const int cible = faireCase(enPassant[0] - 'a', enPassant[1] - '1');
        if (p.piece(cible).vide() && p.priseEnPassantPossible(cible)) p.definirEnPassant(cible);
    }
    if (p.estAttaquee(p.roi(adverse(p.trait_)), p.trait_)) return std::nullopt;
    return p;
}

bool Position::estAttaquee(int c, Couleur par) const {
    const int col = colonneDe(c), rang = rangeeDe(c);
    for (int dc : {-1, 1}) {
        const int r = rang - sensPion(par);
        if (dansPlateau(col + dc, r) && cases_[faireCase(col + dc, r)].est(Type::Pion, par)) return true;
    }
    for (const auto& d : kCavalier)
        if (dansPlateau(col + d[0], rang + d[1]) &&
            cases_[faireCase(col + d[0], rang + d[1])].est(Type::Cavalier, par))
            return true;
    for (int i = 0; i < 8; ++i) {
        const Type glisseur = i < 4 ? Type::Tour : Type::Fou;
        int x = col + kDirections[i][0], y = rang + kDirections[i][1];
        for (int distance = 1; dansPlateau(x, y);
             ++distance, x += kDirections[i][0], y += kDirections[i][1]) {
            const Piece p = cases_[faireCase(x, y)];
            if (p.vide()) continue;
            if (p.couleur == par &&
                (p.type == glisseur || p.type == Type::Dame || (distance == 1 && p.type == Type::Roi)))
                return true;
            break;
        }
    }
    return false;
}

void Position::genererPseudo(ListeCoups& liste, bool capturesSeules) const {
    const Couleur moi = trait_, lui = adverse(moi);
    for (int de = 0; de < 64; ++de) {
        const Piece p = cases_[de];
        if (p.vide() || p.couleur != moi) continue;
        const int col = colonneDe(de), rang = rangeeDe(de);

        if (p.type == Type::Pion) {
            const int sens = sensPion(moi);
            const bool promotion = rang + sens == 0 || rang + sens == 7;
            auto ajouterPion = [&](int vers) {
                if (!promotion) return liste.ajouter(de, vers);
                for (Type t : kPromotions)
                    liste.ajouter(de, vers, t);
            };
            const int devant = faireCase(col, rang + sens);
            if (cases_[devant].vide() && (!capturesSeules || promotion)) {
                ajouterPion(devant);
                const int depart = moi == Couleur::Blanc ? 1 : 6;
                if (rang == depart && cases_[devant + 8 * sens].vide()) liste.ajouter(de, devant + 8 * sens);
            }
            for (int dc : {-1, 1}) {
                if (!dansPlateau(col + dc, rang + sens)) continue;
                const int vers = faireCase(col + dc, rang + sens);
                const Piece cible = cases_[vers];
                if ((!cible.vide() && cible.couleur == lui) || vers == enPassant_) ajouterPion(vers);
            }
            continue;
        }

        auto essayer = [&](int x, int y) {
            if (!dansPlateau(x, y)) return false;
            const int vers = faireCase(x, y);
            const Piece cible = cases_[vers];
            if (cible.vide()) {
                if (!capturesSeules) liste.ajouter(de, vers);
                return true;
            }
            if (cible.couleur == lui) liste.ajouter(de, vers);
            return false;
        };

        if (p.type == Type::Cavalier) {
            for (const auto& d : kCavalier)
                essayer(col + d[0], rang + d[1]);
        } else if (p.type == Type::Roi) {
            for (const auto& d : kDirections)
                essayer(col + d[0], rang + d[1]);
        } else {
            const int debut = p.type == Type::Fou ? 4 : 0;
            const int fin = p.type == Type::Tour ? 4 : 8;
            for (int i = debut; i < fin; ++i)
                for (int n = 1; essayer(col + n * kDirections[i][0], rang + n * kDirections[i][1]); ++n) {
                }
        }
    }

    if (capturesSeules || roques_ == 0) return;
    const int roi = moi == Couleur::Blanc ? 4 : 60;
    const int petit = moi == Couleur::Blanc ? PetitBlanc : PetitNoir;
    const int grand = moi == Couleur::Blanc ? GrandBlanc : GrandNoir;
    if (!(roques_ & (petit | grand)) || estAttaquee(roi, lui)) return;
    if ((roques_ & petit) && cases_[roi + 1].vide() && cases_[roi + 2].vide() && !estAttaquee(roi + 1, lui) &&
        !estAttaquee(roi + 2, lui))
        liste.ajouter(roi, roi + 2);
    if ((roques_ & grand) && cases_[roi - 1].vide() && cases_[roi - 2].vide() && cases_[roi - 3].vide() &&
        !estAttaquee(roi - 1, lui) && !estAttaquee(roi - 2, lui))
        liste.ajouter(roi, roi - 2);
}

bool Position::laisseRoiEnEchec(Coup c) const {
    Position copie = *this;
    copie.jouer(c);
    return copie.estAttaquee(copie.roi(trait_), copie.trait_);
}

std::vector<Coup> Position::coupsLegaux() const {
    ListeCoups pseudo;
    genererPseudo(pseudo);
    std::vector<Coup> legaux;
    legaux.reserve(pseudo.taille);
    for (Coup c : pseudo)
        if (!laisseRoiEnEchec(c)) legaux.push_back(c);
    return legaux;
}

bool Position::aUnCoupLegal() const {
    ListeCoups pseudo;
    genererPseudo(pseudo);
    for (Coup c : pseudo)
        if (!laisseRoiEnEchec(c)) return true;
    return false;
}

int Position::caseCapture(Coup c) const {
    const bool enPassant = cases_[c.de].type == Type::Pion && c.vers == enPassant_;
    return enPassant ? faireCase(colonneDe(c.vers), rangeeDe(c.de)) : c.vers;
}

bool Position::estRoque(Coup c) const {
    return cases_[c.de].type == Type::Roi && std::abs(c.vers - c.de) == 2;
}

bool Position::priseEnPassantPossible(int cible) const {
    const int sens = sensPion(trait_);
    const int rang = rangeeDe(cible) - sens;
    const int victime = faireCase(colonneDe(cible), rang);
    if (!cases_[victime].est(Type::Pion, adverse(trait_))) return false;
    for (int dc : {-1, 1}) {
        const int col = colonneDe(cible) + dc;
        if (!dansPlateau(col, rang) || !cases_[faireCase(col, rang)].est(Type::Pion, trait_)) continue;
        Position copie = *this;
        const Piece pion = copie.cases_[faireCase(col, rang)];
        copie.retirer(faireCase(col, rang));
        copie.retirer(victime);
        copie.poser(cible, pion);
        if (!copie.estAttaquee(copie.roi(trait_), adverse(trait_))) return true;
    }
    return false;
}

void Position::jouer(Coup c) {
    const Piece piece = cases_[c.de];
    const bool roque = estRoque(c);

    retirer(caseCapture(c));
    retirer(c.de);
    poser(c.vers, c.promotion == Type::Vide ? piece : Piece{c.promotion, piece.couleur});

    if (roque) {
        const Coup deplacement = tourDuRoque(c);
        const Piece tour = cases_[deplacement.de];
        retirer(deplacement.de);
        poser(deplacement.vers, tour);
    }

    if (roques_) {
        int droits = roques_;
        for (int touchee : {static_cast<int>(c.de), static_cast<int>(c.vers)}) {
            if (touchee == 4) droits &= ~(PetitBlanc | GrandBlanc);
            if (touchee == 60) droits &= ~(PetitNoir | GrandNoir);
            if (touchee == 7) droits &= ~PetitBlanc;
            if (touchee == 0) droits &= ~GrandBlanc;
            if (touchee == 63) droits &= ~PetitNoir;
            if (touchee == 56) droits &= ~GrandNoir;
        }
        if (droits != roques_) definirRoques(droits);
    }

    trait_ = adverse(trait_);
    cle_ ^= zobrist().traitNoir;

    definirEnPassant(-1);
    if (piece.type == Type::Pion && std::abs(c.vers - c.de) == 16) {
        const int cible = (c.de + c.vers) / 2;
        if (priseEnPassantPossible(cible)) definirEnPassant(cible);
    }
}

bool Position::materielInsuffisant() const {
    int cavaliers = 0, fousClairs = 0, fousSombres = 0;
    for (int c = 0; c < 64; ++c) {
        switch (cases_[c].type) {
            case Type::Vide:
            case Type::Roi:
                break;
            case Type::Cavalier:
                ++cavaliers;
                break;
            case Type::Fou:
                ((colonneDe(c) + rangeeDe(c)) % 2 ? fousClairs : fousSombres)++;
                break;
            default:
                return false;
        }
    }
    if (cavaliers == 0) return fousClairs == 0 || fousSombres == 0;
    return cavaliers == 1 && fousClairs + fousSombres == 0;
}

}
