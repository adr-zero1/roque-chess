#include "../src/interface/Application.h"
#include <array>
#include <cmath>
#include <filesystem>
#include <iostream>
#include <thread>

using namespace echecs;
namespace {

int rates = 0;
void verifier(bool ok, const std::string& nom) {
    if (!ok) ++rates;
    std::cout << (ok ? "  [OK]    " : "  [ECHEC] ") << nom << std::endl;
}
int caseDe(const std::string& s) {
    return faireCase(s[0] - 'a', s[1] - '1');
}

struct Banc {
    std::filesystem::path dossier;
    sf::Vector2u taille{1180, 780};
    Application app{taille};

    void survoler(sf::Vector2f p) { app.traiter(sf::Event::MouseMoved{sf::Vector2i(p)}); }
    void appuyer(sf::Vector2f p) {
        app.traiter(sf::Event::MouseButtonPressed{sf::Mouse::Button::Left, sf::Vector2i(p)});
    }
    void relacher(sf::Vector2f p) {
        app.traiter(sf::Event::MouseButtonReleased{sf::Mouse::Button::Left, sf::Vector2i(p)});
    }
    void cliquer(sf::Vector2f p) {
        survoler(p);
        appuyer(p);
        relacher(p);
    }
    void cliquerCase(const std::string& c) { cliquer(app.jeu()->centreCase(caseDe(c))); }
    void coup(const std::string& de, const std::string& vers) {
        cliquerCase(de);
        cliquerCase(vers);
        passer(0.3f);
    }
    void glisser(const std::string& de, const std::string& vers) {
        const auto a = app.jeu()->centreCase(caseDe(de)), b = app.jeu()->centreCase(caseDe(vers));
        survoler(a);
        appuyer(a);
        survoler((a + b) / 2.f);
        survoler(b);
        relacher(b);
        passer(0.3f);
    }
    void touche(sf::Keyboard::Key k) {
        sf::Event::KeyPressed e;
        e.code = k;
        app.traiter(e);
    }
    void passer(float secondes) {
        for (; secondes > 0.f; secondes -= 0.05f)
            if (app.jeu()) app.mettreAJour(std::min(secondes, 0.05f));
    }
    bool bouton(const std::string& libelle) {
        std::vector<Bouton> tous;
        if (app.jeu()) {
            tous = app.jeu()->boutonsModale();
            tous.insert(tous.end(), app.jeu()->boutons().begin(), app.jeu()->boutons().end());
        } else
            tous = app.menu().boutons();
        for (const Bouton& b : tous)
            if (b.libelle == libelle) {
                cliquer(b.zone.getCenter());
                return b.actif;
            }
        return false;
    }
    void redimensionner(sf::Vector2u t) {
        taille = t;
        app.traiter(sf::Event::Resized{t});
    }
    float dureeIA = 0.f;
    bool attendreIA() {
        dureeIA = 0.f;
        sf::Clock horloge;
        while (dureeIA < 10.f && app.jeu()->iaReflechit()) {
            std::this_thread::sleep_for(std::chrono::milliseconds(10));
            const float dt = horloge.restart().asSeconds();
            app.mettreAJour(dt);
            dureeIA += dt;
        }
        const bool finie = !app.jeu()->iaReflechit();
        passer(0.3f);
        return finie;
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
    const Partie& partie() { return app.jeu()->partie(); }
    std::size_t nb() { return partie().historique().size(); }
    Piece piece(const std::string& c) { return partie().position().piece(caseDe(c)); }
};
Configuration deux(int minutes = 0) {
    return {false, Niveau::Moyen, ChoixCouleur::Blancs, minutes};
}
Position fen(const char* f) {
    return *Position::depuisFen(f);
}

}

int main(int argc, char** argv) {
    Banc b;
    b.dossier = argc > 1 ? argv[1] : "captures";
    std::filesystem::create_directories(b.dossier);

    std::cout << "Menu\n";
    b.capturer("01_menu");
    b.bouton("2 joueurs");
    b.bouton("Blitz");
    b.bouton("5 min");
    b.bouton("Son activé");
    verifier(!b.app.menu().configuration().contreIA && b.app.menu().configuration().minutes == 5,
             "choix du mode et de la pendule");
    b.capturer("02_menu_2_joueurs");
    b.bouton("Jouer");
    verifier(b.app.jeu() != nullptr, "le bouton Jouer lance la partie");

    std::cout << "Deux joueurs\n";
    b.coup("e2", "e4");
    verifier(b.nb() == 1 && b.piece("e4").est(Type::Pion, Couleur::Blanc), "coup par deux clics");
    b.glisser("e7", "e5");
    verifier(b.nb() == 2, "coup par glisser-déposer");
    b.glisser("g1", "g5");
    verifier(b.nb() == 2, "un déplacement illégal est refusé");
    b.touche(sf::Keyboard::Key::Escape);
    b.glisser("e4", "h8");
    b.touche(sf::Keyboard::Key::Escape);
    b.cliquerCase("e5");
    b.cliquerCase("e4");
    verifier(b.nb() == 2, "on ne peut pas jouer les pièces adverses");
    b.cliquer(b.app.jeu()->centreCase(caseDe("e4")));
    b.coup("d2", "d4");
    b.coup("e5", "d4");
    b.cliquerCase("d1");
    b.survoler(b.app.jeu()->centreCase(caseDe("d3")));
    b.capturer("03_partie_selection");
    const double avant = b.app.jeu()->temps(Couleur::Blanc);
    b.passer(2.f);
    verifier(b.app.jeu()->temps(Couleur::Blanc) < avant - 1.9, "la pendule avance");
    b.bouton("Annuler");
    verifier(b.nb() == 3 && b.piece("e5").est(Type::Pion, Couleur::Noir), "annuler");
    const auto e1 = b.app.jeu()->centreCase(caseDe("e1"));
    b.bouton("Retourner");
    verifier(b.app.jeu()->centreCase(caseDe("e1")).y < e1.y, "retourner le plateau");
    b.capturer("04_plateau_retourne");
    b.coup("e5", "d4");
    verifier(b.nb() == 4, "jouer sur le plateau retourné");
    const auto d8 = b.app.jeu()->centreCase(caseDe("d1"));
    b.survoler(d8);
    b.appuyer(d8);
    b.survoler(b.app.jeu()->centreCase(caseDe("d3")) + sf::Vector2f{20.f, 12.f});
    b.capturer("05_glisser");
    b.relacher({3.f, 3.f});
    verifier(b.nb() == 4, "lâcher la pièce hors du plateau annule le geste");
    b.bouton("Menu");
    b.capturer("06_confirmation");
    verifier(b.app.jeu() != nullptr, "quitter demande une confirmation");
    b.bouton("Continuer");
    verifier(b.app.jeu() && b.nb() == 4, "continuer garde la partie");
    b.bouton("Nouvelle partie");
    b.bouton("Abandonner");
    verifier(b.nb() == 0 && b.app.jeu()->temps(Couleur::Blanc) > 299.0, "nouvelle partie remet tout à zéro");

    std::cout << "Mat, échec et temps\n";
    b.coup("f2", "f3");
    b.coup("e7", "e5");
    b.coup("g2", "g4");
    b.coup("d8", "h4");
    verifier(b.partie().etat() == Etat::Mat, "mat détecté");
    b.capturer("07_mat");
    b.bouton("Annuler");
    verifier(!b.partie().terminee() && b.nb() == 3, "annuler après un mat");
    b.app.demarrer(deux(5));
    b.passer(10.f);
    b.coup("e2", "e4");
    b.passer(10.f);
    verifier(b.app.jeu()->temps(Couleur::Blanc) == 300.0 && b.app.jeu()->temps(Couleur::Noir) == 300.0,
             "la pendule attend le premier coup de chaque joueur");
    b.coup("e7", "e5");
    b.passer(301.f);
    verifier(b.partie().etat() == Etat::Temps && b.partie().gagnant() == Couleur::Noir, "défaite au temps");
    b.capturer("08_temps");
    b.bouton("Rejouer");
    verifier(!b.partie().terminee(), "rejouer");

    std::cout << "Cadences\n";
    b.app.demarrer({false, Niveau::Moyen, ChoixCouleur::Blancs, 3, 2});
    b.coup("e2", "e4");
    b.coup("e7", "e5");
    b.passer(5.f);
    const double avantBonus = b.app.jeu()->temps(Couleur::Blanc);
    b.coup("g1", "f3");
    verifier(std::abs(b.app.jeu()->temps(Couleur::Blanc) - (avantBonus + 2.0)) < 0.01,
             "bonus de 2 s après un coup en 3 | 2");
    b.bouton("Annuler");
    verifier(b.app.jeu()->temps(Couleur::Blanc) <= avantBonus, "annuler retire le bonus");
    b.bouton("Menu");
    b.bouton("Abandonner");
    const std::pair<const char*, std::array<const char*, 3>> cadences[] = {
        {"Bullet", {"1 min", "1 | 1", "2 | 1"}},
        {"Blitz", {"3 min", "3 | 2", "5 min"}},
        {"Rapide", {"10 min", "15 | 10", "30 min"}}};
    const Configuration attendues[] = {{false, Niveau::Moyen, ChoixCouleur::Blancs, 1, 0},
                                       {false, Niveau::Moyen, ChoixCouleur::Blancs, 1, 1},
                                       {false, Niveau::Moyen, ChoixCouleur::Blancs, 2, 1},
                                       {false, Niveau::Moyen, ChoixCouleur::Blancs, 3, 0},
                                       {false, Niveau::Moyen, ChoixCouleur::Blancs, 3, 2},
                                       {false, Niveau::Moyen, ChoixCouleur::Blancs, 5, 0},
                                       {false, Niveau::Moyen, ChoixCouleur::Blancs, 10, 0},
                                       {false, Niveau::Moyen, ChoixCouleur::Blancs, 15, 10},
                                       {false, Niveau::Moyen, ChoixCouleur::Blancs, 30, 0}};
    int justes = 0, rang = 0;
    for (const auto& [famille, noms] : cadences) {
        b.bouton(famille);
        for (const char* nom : noms) {
            b.bouton(nom);
            const Configuration& c = b.app.menu().configuration();
            justes += c.minutes == attendues[rang].minutes && c.increment == attendues[rang].increment;
            ++rang;
        }
    }
    verifier(justes == 9, "les 9 cadences du menu sont correctes (" + std::to_string(justes) + "/9)");
    b.bouton("Ordinateur");
    b.bouton("Bullet");
    b.capturer("17_menu_bullet");
    b.bouton("Sans limite");
    verifier(b.app.menu().configuration().minutes == 0, "retour à sans limite");

    std::cout << "Coups spéciaux\n";
    b.app.demarrer(deux(), fen("3rk2r/P5pp/8/8/8/8/6PP/R3K2R w KQk - 0 1"));
    b.coup("e1", "g1");
    verifier(b.piece("f1").est(Type::Tour, Couleur::Blanc), "roque par clic sur la case g1");
    b.coup("h7", "h6");
    b.cliquerCase("a7");
    b.cliquerCase("a8");
    verifier(b.nb() == 2, "la promotion attend un choix");
    b.capturer("09_promotion");
    b.touche(sf::Keyboard::Key::Escape);
    verifier(b.nb() == 2 && b.piece("a7").est(Type::Pion, Couleur::Blanc), "promotion annulable");
    b.cliquerCase("a7");
    b.cliquerCase("a8");
    b.cliquer(b.app.jeu()->boutonsModale().at(3).zone.getCenter());
    b.passer(0.3f);
    verifier(b.piece("a8").est(Type::Cavalier, Couleur::Blanc), "sous-promotion en cavalier");
    b.app.demarrer(deux(), fen("4k3/8/8/8/3p4/8/4P3/R3K3 w Q - 0 1"));
    b.coup("e2", "e4");
    b.cliquerCase("d4");
    b.cliquerCase("e3");
    b.passer(0.1f);
    b.capturer("10_en_passant_animation");
    b.passer(0.3f);
    verifier(b.piece("e4").vide() && b.piece("e3").est(Type::Pion, Couleur::Noir), "prise en passant");
    b.app.demarrer(deux(), fen("4k3/8/8/8/8/8/8/R3K3 w Q - 0 1"));
    b.coup("a1", "a8");
    b.capturer("11_echec");

    std::cout << "Contre l'ordinateur\n";
    b.app.demarrer({true, Niveau::Difficile, ChoixCouleur::Blancs, 0});
    b.cliquerCase("e2");
    b.cliquerCase("e4");
    verifier(b.app.jeu()->iaReflechit(), "l'ordinateur réfléchit");
    sf::Clock horloge;
    float pire = 0.f;
    sf::RenderTexture ecran(b.taille);
    b.app.dessiner(ecran);
    ecran.display();
    for (int i = 0; i < 40; ++i) {
        horloge.restart();
        b.app.mettreAJour(0.016f);
        b.app.dessiner(ecran);
        ecran.display();
        pire = std::max(pire, horloge.getElapsedTime().asSeconds());
    }
    verifier(pire < 0.1f,
             "l'affichage n'est pas bloqué (pire image : " + std::to_string(int(pire * 1000)) + " ms)");
    b.coup("d2", "d4");
    verifier(b.nb() == 1, "impossible de jouer à la place de l'ordinateur");
    b.capturer("12_reflexion");
    horloge.restart();
    b.bouton("Annuler");
    verifier(b.nb() == 0 && !b.app.jeu()->iaReflechit() && horloge.getElapsedTime().asSeconds() < 0.3f,
             "annuler interrompt la réflexion");
    b.coup("e2", "e4");
    verifier(b.attendreIA() && b.nb() == 2, "l'ordinateur répond");
    verifier(b.dureeIA > 1.f && b.dureeIA < 6.f,
             "il prend le temps de réfléchir (" + std::to_string(b.dureeIA).substr(0, 3) + " s)");
    b.bouton("Annuler");
    verifier(b.nb() == 0, "annuler reprend les deux derniers coups");
    b.app.demarrer({true, Niveau::Facile, ChoixCouleur::Noirs, 10});
    verifier(b.attendreIA() && b.nb() == 1, "avec les Noirs, l'ordinateur commence");
    verifier(!b.bouton("Annuler") && b.nb() == 1, "rien à annuler avant le premier coup du joueur");
    b.capturer("13_joueur_noir");
    b.app.demarrer({true, Niveau::Difficile, ChoixCouleur::Noirs, 0});
    horloge.restart();
    b.bouton("Menu");
    verifier(!b.app.jeu() && horloge.getElapsedTime().asSeconds() < 0.3f,
             "retour au menu pendant la réflexion");

    std::cout << "Longue partie et tailles de fenêtre\n";
    b.app.demarrer(deux(10));
    for (int i = 0; i < 90 && !b.partie().terminee(); ++i) {
        const auto& l = b.partie().coupsLegaux();
        Coup c = l[(i * 7 + 3) % l.size()];
        for (const Coup& x : l)
            if (!b.partie().position().pieceCapturee(x).vide() && i % 3 == 0) c = x;
        const std::size_t n = b.nb();
        b.coup(nomCase(c.de), nomCase(c.vers));
        if (c.promotion != Type::Vide) {
            b.cliquer(b.app.jeu()->boutonsModale().at(0).zone.getCenter());
            b.passer(0.3f);
        }
        if (b.nb() != n + 1) {
            verifier(false, "coup non joué : " + nomCase(c.de) + nomCase(c.vers));
            break;
        }
    }
    verifier(b.nb() > 40, "partie de " + std::to_string(b.nb()) + " demi-coups jouée à la souris");
    b.capturer("14_longue_partie");
    for (auto t : {sf::Vector2u{620, 480}, {2000, 700}, {800, 1200}, {640, 658}, {720, 838}, {2360, 1560}}) {
        b.redimensionner(t);
        const auto a = b.app.jeu()->centreCase(caseDe("a1")), h = b.app.jeu()->centreCase(caseDe("h1")),
                   a8 = b.app.jeu()->centreCase(caseDe("a8"));
        bool dedans = true;
        for (const Bouton& x : b.app.jeu()->boutons())
            dedans &= x.zone.position.x >= 0 && x.zone.position.y >= 0 &&
                      x.zone.position.x + x.zone.size.x <= t.x && x.zone.position.y + x.zone.size.y <= t.y;
        verifier(std::abs((h.x - a.x) - (a.y - a8.y)) < 0.5f && dedans,
                 "plateau carré et boutons visibles en " + std::to_string(t.x) + "x" + std::to_string(t.y));
        b.capturer("15_taille_" + std::to_string(t.x) + "x" + std::to_string(t.y));
    }
    b.redimensionner({720, 520});
    b.app.demarrer(deux());
    b.bouton("Menu");
    b.capturer("16_menu_petit");

    std::cout << (rates ? "\nDes tests ont échoué\n" : "\nTous les tests d'interface sont réussis\n");
    return rates ? 1 : 0;
}
