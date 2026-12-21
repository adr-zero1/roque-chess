#pragma once
#include <string>

enum class Langue { Francais, Anglais, Arabe };
inline constexpr int kNombreLangues = 3;

enum class Texte {
    Titre,
    Adversaire,
    Ordinateur,
    DeuxJoueurs,
    Niveau,
    Facile,
    Moyen,
    Difficile,
    VousJouez,
    Blancs,
    Noirs,
    AuHasard,
    Cadence,
    SansLimite,
    Bullet,
    Blitz,
    Rapide,
    Jouer,
    SonActive,
    SonCoupe,
    Quitter,
    Annuler,
    Retourner,
    NouvellePartie,
    Menu,
    Rejouer,
    VoirPlateau,
    Continuer,
    Abandonner,
    Vous,
    OrdinateurFacile,
    OrdinateurMoyen,
    OrdinateurDifficile,
    BlancsGagnent,
    NoirsGagnent,
    PartieNulle,
    OrdinateurJoue,
    EchecAVous,
    AVous,
    EchecBlancs,
    EchecNoirs,
    TraitBlancs,
    TraitNoirs,
    QuestionAbandon,
    DetailAbandon,
    VousGagnez,
    OrdinateurGagne,
    Mat,
    Pat,
    Repetition,
    MaterielInsuffisant,
    TempsEcoule,
    TempsNulle,
    Nombre
};

const char* traduire(Langue langue, Texte texte);
std::string nomMinutes(Langue langue, int minutes);
std::string traduireNotation(Langue langue, std::string notation);
const char* codeLangue(Langue langue);
Langue langueDepuisCode(const std::string& code);
Langue langueSuivante(Langue langue);
