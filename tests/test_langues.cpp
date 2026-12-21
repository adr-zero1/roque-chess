#include "../src/interface/Application.h"
#include "../src/interface/Arabe.h"
#include <algorithm>
#include <filesystem>
#include <iostream>

using namespace echecs;

namespace {

int rates = 0;
void verifier(bool ok, const std::string& nom) {
    if (!ok) ++rates;
    std::cout << (ok ? "  [OK]    " : "  [ECHEC] ") << nom << std::endl;
}

std::u32string decoder(const std::string& s) {
    return sf::String::fromUtf8(s.begin(), s.end()).toUtf32();
}

void formes() {
    std::cout << "Écriture arabe\n";
    verifier(mettreEnFormeArabe(U"شطرنج") == U"\uFE9E\uFEE7\uFEAE\uFEC4\uFEB7", "lettres liées");
    verifier(mettreEnFormeArabe(U"الأبيض") == U"\uFEBE\uFEF4\uFE91\uFEF7\u0627", "ligature lam-alef isolée");
    verifier(mettreEnFormeArabe(U"بلا") == U"\uFEFC\uFE91", "ligature lam-alef liée");
    verifier(mettreEnFormeArabe(U"30 د") == U"\u062F 30", "les nombres restent de gauche à droite");
    verifier(mettreEnFormeArabe(U"(د)") == U"(\u062F)", "les parenthèses sont retournées");
    verifier(!contientArabe(U"Échecs 3 | 2") && contientArabe(U"3 دقائق"), "détection de l'arabe");
}

void traductions(const Ressources& r) {
    std::cout << "Traductions\n";
    bool complet = true;
    for (int i = 0; i < static_cast<int>(Texte::Nombre); ++i)
        for (int l = 0; l < kNombreLangues; ++l) {
            const std::u32string t = decoder(traduire(static_cast<Langue>(l), static_cast<Texte>(i)));
            const bool arabe = contientArabe(t);
            complet &= arabe == (l == static_cast<int>(Langue::Arabe));
            for (const Police* p : {&r.normale(), &r.grasse(), &r.titre()})
                for (char32_t c : arabe ? mettreEnFormeArabe(t) : t)
                    complet &= (arabe ? p->arabe : p->latine).hasGlyph(c);
        }
    verifier(complet, "tous les textes existent et s'affichent dans les trois langues");
    verifier(traduireNotation(Langue::Anglais, "Cbd7+") == "Nbd7+" &&
                 traduireNotation(Langue::Anglais, "Rxf7") == "Kxf7" &&
                 traduireNotation(Langue::Arabe, "exd8=D#") == "exd8=Q#" &&
                 traduireNotation(Langue::Anglais, "O-O-O") == "O-O-O" &&
                 traduireNotation(Langue::Francais, "Cf3") == "Cf3",
             "notation des coups");
    verifier(nomMinutes(Langue::Arabe, 1) == "1 دقيقة" && nomMinutes(Langue::Arabe, 5) == "5 دقائق" &&
                 nomMinutes(Langue::Arabe, 30) == "30 دقيقة" && nomMinutes(Langue::Anglais, 5) == "5 min",
             "minutes");
    bool codes = langueDepuisCode("inconnu") == Langue::Francais;
    for (int l = 0; l < kNombreLangues; ++l)
        codes &= langueDepuisCode(codeLangue(static_cast<Langue>(l))) == static_cast<Langue>(l);
    verifier(codes, "langue enregistrée puis relue");

    struct Groupe {
        const Police& police;
        float taille, largeur;
        std::vector<Texte> textes;
    };
    const Groupe groupes[] = {
        {r.titre(),
         23.f,
         204.f,
         {Texte::BlancsGagnent, Texte::NoirsGagnent, Texte::PartieNulle, Texte::OrdinateurJoue,
          Texte::EchecAVous, Texte::AVous, Texte::EchecBlancs, Texte::EchecNoirs, Texte::TraitBlancs,
          Texte::TraitNoirs}},
        {r.grasse(),
         16.f,
         160.f,
         {Texte::Vous, Texte::OrdinateurFacile, Texte::OrdinateurMoyen, Texte::OrdinateurDifficile}},
        {r.titre(),
         32.f,
         368.f,
         {Texte::VousGagnez, Texte::OrdinateurGagne, Texte::BlancsGagnent, Texte::NoirsGagnent}},
        {r.titre(), 25.f, 368.f, {Texte::QuestionAbandon}},
        {r.normale(),
         16.f,
         368.f,
         {Texte::DetailAbandon, Texte::Mat, Texte::Pat, Texte::Repetition, Texte::MaterielInsuffisant,
          Texte::TempsEcoule, Texte::TempsNulle}},
        {r.normale(), 15.f, 90.f, {Texte::SonActive, Texte::SonCoupe}},
        {r.grasse(), 15.f, 137.f, {Texte::Annuler, Texte::Retourner, Texte::NouvellePartie, Texte::Menu}},
        {r.grasse(), 16.f, 161.f, {Texte::VoirPlateau, Texte::Menu, Texte::Continuer, Texte::Abandonner}},
        {r.grasse(),
         16.f,
         130.f,
         {Texte::Facile, Texte::Moyen, Texte::Difficile, Texte::Blancs, Texte::Noirs, Texte::AuHasard}},
        {r.grasse(), 16.f, 95.f, {Texte::SansLimite, Texte::Bullet, Texte::Blitz, Texte::Rapide}}};
    bool tient = true;
    for (const Groupe& g : groupes)
        for (Texte t : g.textes)
            for (int l = 0; l < kNombreLangues; ++l) {
                const std::string mot = traduire(static_cast<Langue>(l), t);
                const float largeur = largeurTexte(g.police, mot, g.taille);
                if (largeur <= g.largeur) continue;
                tient = false;
                std::cout << "          trop long : " << mot << " (" << largeur << " > " << g.largeur
                          << ")\n";
            }
    verifier(tient, "aucun texte n'est coupé");
}

struct Banc {
    std::filesystem::path dossier;
    sf::Vector2u taille{1180, 780};
    Application app{taille};

    void cliquer(sf::Vector2f p) {
        app.traiter(sf::Event::MouseMoved{sf::Vector2i(p)});
        app.traiter(sf::Event::MouseButtonPressed{sf::Mouse::Button::Left, sf::Vector2i(p)});
        app.traiter(sf::Event::MouseButtonReleased{sf::Mouse::Button::Left, sf::Vector2i(p)});
    }
    std::vector<Bouton> boutons() {
        if (!app.jeu()) return app.menu().boutons();
        std::vector<Bouton> tous = app.jeu()->boutonsModale();
        tous.insert(tous.end(), app.jeu()->boutons().begin(), app.jeu()->boutons().end());
        return tous;
    }
    const Bouton* trouver(const std::vector<Bouton>& tous, const std::string& libelle) {
        const auto it =
            std::find_if(tous.begin(), tous.end(), [&](const Bouton& b) { return b.libelle == libelle; });
        return it == tous.end() ? nullptr : &*it;
    }
    bool bouton(const std::string& libelle) {
        const auto tous = boutons();
        const Bouton* b = trouver(tous, libelle);
        if (b) cliquer(b->zone.getCenter());
        return b;
    }
    bool bouton(Texte t) { return bouton(traduire(app.langue(), t)); }
    void coup(const std::string& c) {
        for (int i : {0, 2})
            cliquer(app.jeu()->centreCase(faireCase(c[i] - 'a', c[i + 1] - '1')));
        app.mettreAJour(0.3f);
        app.mettreAJour(0.01f);
    }
    bool dedans() {
        const auto tous = boutons();
        return std::all_of(tous.begin(), tous.end(), [&](const Bouton& b) {
            const sf::Vector2f fin = b.zone.position + b.zone.size;
            return b.zone.position.x >= 0.f && b.zone.position.y >= 0.f && fin.x <= taille.x &&
                   fin.y <= taille.y;
        });
    }
    void capturer(const std::string& nom) {
        sf::ContextSettings r;
        r.antiAliasingLevel = std::min(8u, sf::RenderTexture::getMaximumAntiAliasingLevel());
        sf::RenderTexture image(taille, r);
        app.dessiner(image);
        image.display();
        if (!image.getTexture().copyToImage().saveToFile(dossier / (nom + ".png")))
            verifier(false, "capture " + nom);
    }
    void redimensionner(sf::Vector2u t) {
        taille = t;
        app.traiter(sf::Event::Resized{t});
    }
};

void ecrans(Banc& b, const std::string& libelle, Langue langue) {
    const std::string code = codeLangue(langue);
    std::cout << "Écrans en " << code << "\n";
    b.redimensionner({1180, 780});
    b.bouton(libelle);
    verifier(b.app.langue() == langue && b.bouton(Texte::Blitz), "changer de langue dans le menu");
    b.capturer(code + "_1_menu");
    b.bouton(Texte::DeuxJoueurs);
    b.bouton(Texte::Jouer);
    for (const char* c : {"e2e4", "e7e5", "g1f3", "b8c6", "f1b5", "a7a6", "b5c6", "d7c6"})
        b.coup(c);
    verifier(b.app.jeu() && b.app.jeu()->partie().historique().size() == 8, "jouer une partie");
    b.capturer(code + "_2_partie");
    const auto boutons = b.boutons();
    const Bouton *annuler = b.trouver(boutons, traduire(langue, Texte::Annuler)),
                 *retourner = b.trouver(boutons, traduire(langue, Texte::Retourner));
    const bool inverse = langue == Langue::Arabe;
    verifier(annuler && retourner && (annuler->zone.position.x > retourner->zone.position.x) == inverse,
             "sens de lecture");
    verifier(b.app.jeu()->centreCase(0).x < b.app.jeu()->centreCase(7).x, "le plateau n'est pas inversé");
    b.bouton(Texte::Menu);
    b.capturer(code + "_3_confirmation");
    b.bouton(Texte::Continuer);
    for (sf::Vector2u t : {sf::Vector2u{620, 480}, {720, 838}, {2360, 1560}}) {
        b.redimensionner(t);
        const std::string nom = std::to_string(t.x) + "x" + std::to_string(t.y);
        verifier(b.dedans(), "boutons visibles en " + nom);
        b.capturer(code + "_4_" + nom);
    }
    b.redimensionner({1180, 780});
    b.app.demarrer({true, Niveau::Moyen, ChoixCouleur::Blancs, 3, 2},
                   *Position::depuisFen("7k/R7/1R6/8/8/8/8/K7 w - - 0 1"));
    b.coup("b6b8");
    verifier(b.app.jeu()->partie().etat() == Etat::Mat, "mat");
    b.capturer(code + "_5_victoire");
    b.bouton(Texte::Menu);
    b.redimensionner({620, 480});
    verifier(!b.app.jeu() && b.dedans(), "menu visible en 620x480");
    b.bouton(Texte::Ordinateur);
    b.capturer(code + "_6_menu_petit");
}

}

int main(int argc, char** argv) {
    formes();
    Ressources ressources;
    traductions(ressources);

    Banc b;
    b.dossier = argc > 1 ? argv[1] : "captures_langues";
    std::filesystem::create_directories(b.dossier);
    ecrans(b, "EN", Langue::Anglais);
    ecrans(b, "عربي", Langue::Arabe);
    ecrans(b, "FR", Langue::Francais);

    std::cout << "Changer de langue pendant une partie\n";
    b.app.demarrer({false, Niveau::Moyen, ChoixCouleur::Blancs, 0, 0});
    b.coup("e2e4");
    sf::Event::KeyPressed touche;
    touche.code = sf::Keyboard::Key::L;
    b.app.traiter(touche);
    b.app.traiter(touche);
    verifier(b.app.langue() == Langue::Arabe && b.app.jeu()->partie().historique().size() == 1,
             "la touche L garde la partie en cours");
    b.coup("e7e5");
    verifier(b.app.jeu()->partie().historique().size() == 2, "la partie continue après le changement");

    std::cout << (rates ? "\nDes tests ont échoué\n" : "\nTous les tests des langues sont réussis\n");
    return rates ? 1 : 0;
}
