#include "Langue.h"
#include <array>

namespace {

struct Traduction {
    Texte cle;
    std::array<const char*, kNombreLangues> textes;
};

constexpr std::array<Traduction, static_cast<std::size_t>(Texte::Nombre)> kTraductions{{
    {Texte::Titre, {"Échecs", "Chess", "شطرنج"}},
    {Texte::Adversaire, {"Adversaire", "Opponent", "الخصم"}},
    {Texte::Ordinateur, {"Ordinateur", "Computer", "الحاسوب"}},
    {Texte::DeuxJoueurs, {"2 joueurs", "2 players", "لاعبان"}},
    {Texte::Niveau, {"Niveau", "Level", "المستوى"}},
    {Texte::Facile, {"Facile", "Easy", "سهل"}},
    {Texte::Moyen, {"Moyen", "Medium", "متوسط"}},
    {Texte::Difficile, {"Difficile", "Hard", "صعب"}},
    {Texte::VousJouez, {"Vous jouez", "You play", "لونك"}},
    {Texte::Blancs, {"Blancs", "White", "الأبيض"}},
    {Texte::Noirs, {"Noirs", "Black", "الأسود"}},
    {Texte::AuHasard, {"Au hasard", "Random", "عشوائي"}},
    {Texte::Cadence, {"Cadence", "Time control", "الوقت"}},
    {Texte::SansLimite, {"Sans limite", "No limit", "بلا حدود"}},
    {Texte::Bullet, {"Bullet", "Bullet", "رصاصة"}},
    {Texte::Blitz, {"Blitz", "Blitz", "خاطف"}},
    {Texte::Rapide, {"Rapide", "Rapid", "سريع"}},
    {Texte::Jouer, {"Jouer", "Play", "العب"}},
    {Texte::SonActive, {"Son activé", "Sound on", "الصوت مفعل"}},
    {Texte::SonCoupe, {"Son coupé", "Sound off", "الصوت مغلق"}},
    {Texte::Quitter, {"Quitter", "Quit", "خروج"}},
    {Texte::Annuler, {"Annuler", "Undo", "تراجع"}},
    {Texte::Retourner, {"Retourner", "Flip board", "قلب الرقعة"}},
    {Texte::NouvellePartie, {"Nouvelle partie", "New game", "مباراة جديدة"}},
    {Texte::Menu, {"Menu", "Menu", "القائمة"}},
    {Texte::Rejouer, {"Rejouer", "Play again", "العب مجددا"}},
    {Texte::VoirPlateau, {"Voir le plateau", "View board", "عرض الرقعة"}},
    {Texte::Continuer, {"Continuer", "Keep playing", "متابعة"}},
    {Texte::Abandonner, {"Abandonner", "Resign", "انسحاب"}},
    {Texte::Vous, {"Vous", "You", "أنت"}},
    {Texte::OrdinateurFacile, {"Ordinateur (facile)", "Computer (easy)", "الحاسوب (سهل)"}},
    {Texte::OrdinateurMoyen, {"Ordinateur (moyen)", "Computer (medium)", "الحاسوب (متوسط)"}},
    {Texte::OrdinateurDifficile, {"Ordinateur (difficile)", "Computer (hard)", "الحاسوب (صعب)"}},
    {Texte::BlancsGagnent, {"Les Blancs gagnent", "White wins", "فاز الأبيض"}},
    {Texte::NoirsGagnent, {"Les Noirs gagnent", "Black wins", "فاز الأسود"}},
    {Texte::PartieNulle, {"Partie nulle", "Draw", "تعادل"}},
    {Texte::OrdinateurJoue, {"L'ordinateur joue…", "Thinking…", "الحاسوب يفكر…"}},
    {Texte::EchecAVous, {"Échec ! À vous", "Check! Your move", "كش! دورك"}},
    {Texte::AVous, {"À vous de jouer", "Your move", "دورك"}},
    {Texte::EchecBlancs, {"Échec aux Blancs", "White in check", "كش للأبيض"}},
    {Texte::EchecNoirs, {"Échec aux Noirs", "Black in check", "كش للأسود"}},
    {Texte::TraitBlancs, {"Trait aux Blancs", "White to move", "دور الأبيض"}},
    {Texte::TraitNoirs, {"Trait aux Noirs", "Black to move", "دور الأسود"}},
    {Texte::QuestionAbandon, {"Abandonner la partie ?", "Resign this game?", "هل تريد الانسحاب؟"}},
    {Texte::DetailAbandon,
     {"La partie en cours sera perdue.", "The current game will be lost.", "ستفقد المباراة الحالية."}},
    {Texte::VousGagnez, {"Vous avez gagné !", "You win!", "لقد فزت!"}},
    {Texte::OrdinateurGagne, {"L'ordinateur gagne", "The computer wins", "فاز الحاسوب"}},
    {Texte::Mat, {"Échec et mat", "Checkmate", "كش مات"}},
    {Texte::Pat, {"Pat : aucun coup légal", "Stalemate: no legal move", "جمود: لا توجد نقلة قانونية"}},
    {Texte::Repetition,
     {"Triple répétition de la position", "Threefold repetition", "تكرار الوضعية ثلاث مرات"}},
    {Texte::MaterielInsuffisant,
     {"Matériel insuffisant pour mater", "Insufficient material", "القطع غير كافية لكش مات"}},
    {Texte::TempsEcoule, {"Temps écoulé", "Out of time", "انتهى الوقت"}},
    {Texte::TempsNulle,
     {"Temps écoulé, mais il ne reste qu'un roi en face", "Out of time, but only a king is left to win",
      "انتهى الوقت، لكن الخصم لديه ملك فقط"}},
}};

constexpr bool tableComplete() {
    for (std::size_t i = 0; i < kTraductions.size(); ++i) {
        if (static_cast<std::size_t>(kTraductions[i].cle) != i) return false;
        for (const char* texte : kTraductions[i].textes)
            if (!texte || !*texte) return false;
    }
    return true;
}
static_assert(tableComplete());

constexpr std::array<const char*, kNombreLangues> kCodes{"fr", "en", "ar"};

}

const char* traduire(Langue langue, Texte texte) {
    return kTraductions[static_cast<std::size_t>(texte)].textes[static_cast<std::size_t>(langue)];
}

std::string nomMinutes(Langue langue, int minutes) {
    const std::string nombre = std::to_string(minutes);
    if (langue != Langue::Arabe) return nombre + " min";
    return nombre + (minutes >= 3 && minutes <= 10 ? " دقائق" : " دقيقة");
}

std::string traduireNotation(Langue langue, std::string notation) {
    if (langue == Langue::Francais) return notation;
    const std::string francais = "RDTFC", anglais = "KQRBN";
    for (char& c : notation)
        if (const auto i = francais.find(c); i != std::string::npos) c = anglais[i];
    return notation;
}

const char* codeLangue(Langue langue) {
    return kCodes[static_cast<std::size_t>(langue)];
}

Langue langueDepuisCode(const std::string& code) {
    for (std::size_t i = 0; i < kCodes.size(); ++i)
        if (code == kCodes[i]) return static_cast<Langue>(i);
    return Langue::Francais;
}

Langue langueSuivante(Langue langue) {
    return static_cast<Langue>((static_cast<int>(langue) + 1) % kNombreLangues);
}
