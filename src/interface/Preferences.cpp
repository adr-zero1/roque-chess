#include "Preferences.h"
#include <cstdlib>
#include <filesystem>
#include <fstream>

namespace {

std::filesystem::path fichierLangue() {
    const auto variable = [](const char* nom) {
        const char* valeur = std::getenv(nom);
        return std::filesystem::path(valeur ? valeur : "");
    };
#if defined(_WIN32)
    const std::filesystem::path base = variable("APPDATA");
#elif defined(__APPLE__)
    const std::filesystem::path maison = variable("HOME");
    const std::filesystem::path base = maison.empty() ? maison : maison / "Library" / "Application Support";
#else
    const std::filesystem::path configuration = variable("XDG_CONFIG_HOME"), maison = variable("HOME");
    const std::filesystem::path base =
        !configuration.empty() || maison.empty() ? configuration : maison / ".config";
#endif
    return base.empty() ? base : base / "roque-chess" / "langue.txt";
}

}

Langue lireLangue() {
    std::ifstream fichier(fichierLangue());
    std::string code;
    fichier >> code;
    return langueDepuisCode(code);
}

void enregistrerLangue(Langue langue) {
    const std::filesystem::path chemin = fichierLangue();
    if (chemin.empty()) return;
    std::error_code erreur;
    std::filesystem::create_directories(chemin.parent_path(), erreur);
    std::ofstream(chemin) << codeLangue(langue) << "\n";
}
