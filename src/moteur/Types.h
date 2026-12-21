#pragma once
#include <array>
#include <cstdint>
#include <string>

namespace echecs {

enum class Couleur : std::uint8_t { Blanc, Noir };
enum class Type : std::uint8_t { Vide, Pion, Cavalier, Fou, Tour, Dame, Roi };

constexpr Couleur adverse(Couleur c) {
    return c == Couleur::Blanc ? Couleur::Noir : Couleur::Blanc;
}
constexpr int indice(Couleur c) {
    return static_cast<int>(c);
}
constexpr int indice(Type t) {
    return static_cast<int>(t);
}

struct Piece {
    Type type = Type::Vide;
    Couleur couleur = Couleur::Blanc;
    constexpr bool vide() const { return type == Type::Vide; }
    constexpr bool est(Type t, Couleur c) const { return type == t && couleur == c; }
    constexpr bool operator==(const Piece& p) const {
        return type == p.type && (type == Type::Vide || couleur == p.couleur);
    }
};

constexpr int faireCase(int colonne, int rangee) {
    return rangee * 8 + colonne;
}
constexpr int colonneDe(int c) {
    return c & 7;
}
constexpr int rangeeDe(int c) {
    return c >> 3;
}
constexpr bool dansPlateau(int colonne, int rangee) {
    return colonne >= 0 && colonne < 8 && rangee >= 0 && rangee < 8;
}
inline std::string nomCase(int c) {
    return {static_cast<char>('a' + colonneDe(c)), static_cast<char>('1' + rangeeDe(c))};
}

struct Coup {
    std::int8_t de = -1;
    std::int8_t vers = -1;
    Type promotion = Type::Vide;
    constexpr bool valide() const { return de >= 0; }
    constexpr bool operator==(const Coup& c) const {
        return de == c.de && vers == c.vers && promotion == c.promotion;
    }
};

constexpr Coup tourDuRoque(Coup roi) {
    const bool petit = roi.vers > roi.de;
    return {static_cast<std::int8_t>(petit ? roi.de + 3 : roi.de - 4),
            static_cast<std::int8_t>(petit ? roi.de + 1 : roi.de - 1)};
}

struct ListeCoups {
    std::array<Coup, 256> coups;
    int taille = 0;
    void ajouter(int de, int vers, Type promotion = Type::Vide) {
        coups[taille++] = {static_cast<std::int8_t>(de), static_cast<std::int8_t>(vers), promotion};
    }
    Coup* begin() { return coups.data(); }
    Coup* end() { return coups.data() + taille; }
    const Coup* begin() const { return coups.data(); }
    const Coup* end() const { return coups.data() + taille; }
};

}
