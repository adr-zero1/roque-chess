#include "Arabe.h"
#include <algorithm>
#include <array>

namespace {

enum class Liaison { Aucune, Droite, Double };

struct Lettre {
    char32_t base;
    char32_t formes;
    Liaison liaison;
};

constexpr char32_t kLam = 0x0644;
constexpr std::array<Lettre, 36> kLettres{{
    {0x0621, 0xFE80, Liaison::Aucune}, {0x0622, 0xFE81, Liaison::Droite}, {0x0623, 0xFE83, Liaison::Droite},
    {0x0624, 0xFE85, Liaison::Droite}, {0x0625, 0xFE87, Liaison::Droite}, {0x0626, 0xFE89, Liaison::Double},
    {0x0627, 0xFE8D, Liaison::Droite}, {0x0628, 0xFE8F, Liaison::Double}, {0x0629, 0xFE93, Liaison::Droite},
    {0x062A, 0xFE95, Liaison::Double}, {0x062B, 0xFE99, Liaison::Double}, {0x062C, 0xFE9D, Liaison::Double},
    {0x062D, 0xFEA1, Liaison::Double}, {0x062E, 0xFEA5, Liaison::Double}, {0x062F, 0xFEA9, Liaison::Droite},
    {0x0630, 0xFEAB, Liaison::Droite}, {0x0631, 0xFEAD, Liaison::Droite}, {0x0632, 0xFEAF, Liaison::Droite},
    {0x0633, 0xFEB1, Liaison::Double}, {0x0634, 0xFEB5, Liaison::Double}, {0x0635, 0xFEB9, Liaison::Double},
    {0x0636, 0xFEBD, Liaison::Double}, {0x0637, 0xFEC1, Liaison::Double}, {0x0638, 0xFEC5, Liaison::Double},
    {0x0639, 0xFEC9, Liaison::Double}, {0x063A, 0xFECD, Liaison::Double}, {0x0641, 0xFED1, Liaison::Double},
    {0x0642, 0xFED5, Liaison::Double}, {0x0643, 0xFED9, Liaison::Double}, {0x0644, 0xFEDD, Liaison::Double},
    {0x0645, 0xFEE1, Liaison::Double}, {0x0646, 0xFEE5, Liaison::Double}, {0x0647, 0xFEE9, Liaison::Double},
    {0x0648, 0xFEED, Liaison::Droite}, {0x0649, 0xFEEF, Liaison::Droite}, {0x064A, 0xFEF1, Liaison::Double},
}};

const Lettre* trouver(char32_t c) {
    const auto it =
        std::find_if(kLettres.begin(), kLettres.end(), [&](const Lettre& l) { return l.base == c; });
    return it == kLettres.end() ? nullptr : &*it;
}

char32_t lamAlef(char32_t alef) {
    switch (alef) {
        case 0x0622:
            return 0xFEF5;
        case 0x0623:
            return 0xFEF7;
        case 0x0625:
            return 0xFEF9;
        case 0x0627:
            return 0xFEFB;
        default:
            return 0;
    }
}

std::u32string lier(const std::u32string& texte) {
    std::u32string resultat;
    bool precedenteLiee = false;
    for (std::size_t i = 0; i < texte.size(); ++i) {
        const Lettre* lettre = trouver(texte[i]);
        if (!lettre) {
            resultat += texte[i];
            precedenteLiee = false;
            continue;
        }
        const char32_t suivante = i + 1 < texte.size() ? texte[i + 1] : 0;
        if (const char32_t ligature = lettre->base == kLam ? lamAlef(suivante) : 0) {
            resultat += ligature + (precedenteLiee ? 1 : 0);
            precedenteLiee = false;
            ++i;
            continue;
        }
        const Lettre* apres = trouver(suivante);
        const bool avant = precedenteLiee && lettre->liaison != Liaison::Aucune;
        const bool lieeApres =
            lettre->liaison == Liaison::Double && apres && apres->liaison != Liaison::Aucune;
        if (!avant && !lieeApres)
            resultat += lettre->base;
        else
            resultat += lettre->formes + (avant && lieeApres ? 3 : lieeApres ? 2 : 1);
        precedenteLiee = lieeApres;
    }
    return resultat;
}

bool deGaucheADroite(char32_t c) {
    return (c >= U'0' && c <= U'9') || (c >= U'A' && c <= U'Z') || (c >= U'a' && c <= U'z');
}

char32_t miroir(char32_t c) {
    return c == U'(' ? U')' : c == U')' ? U'(' : c;
}

}

bool contientArabe(const std::u32string& texte) {
    return std::any_of(texte.begin(), texte.end(), [](char32_t c) { return c >= 0x0600 && c <= 0x06FF; });
}

std::u32string mettreEnFormeArabe(const std::u32string& texte) {
    std::u32string visuel = lier(texte);
    std::reverse(visuel.begin(), visuel.end());
    for (auto debut = visuel.begin(); debut != visuel.end();) {
        if (!deGaucheADroite(*debut)) {
            *debut = miroir(*debut);
            ++debut;
            continue;
        }
        const auto fin = std::find_if_not(debut, visuel.end(), deGaucheADroite);
        std::reverse(debut, fin);
        debut = fin;
    }
    return visuel;
}
