#include "../src/moteur/Partie.h"
#include <algorithm>
#include <cstdlib>
#include <iostream>
#include <random>

using namespace echecs;

static int echecsTests = 0, total = 0;
static void verifier(bool ok, const std::string& nom) {
    ++total;
    if (!ok) ++echecsTests;
    std::cout << (ok ? "  [OK]    " : "  [ECHEC] ") << nom << "\n";
}

static std::uint64_t perft(const Position& p, int profondeur) {
    if (profondeur == 0) return 1;
    std::uint64_t n = 0;
    for (Coup c : p.coupsLegaux()) {
        Position q = p;
        q.jouer(c);
        n += perft(q, profondeur - 1);
    }
    return n;
}
static void testerPerft(const std::string& nom, const std::string& fen, std::vector<std::uint64_t> attendus) {
    const auto p = Position::depuisFen(fen);
    for (std::size_t i = 0; i < attendus.size(); ++i) {
        const auto n = perft(*p, static_cast<int>(i) + 1);
        verifier(n == attendus[i], "perft " + nom + " profondeur " + std::to_string(i + 1) + " = " +
                                       std::to_string(n) + " (attendu " + std::to_string(attendus[i]) + ")");
    }
}

static Coup coup(const std::string& s) {
    Coup c;
    c.de = static_cast<std::int8_t>(faireCase(s[0] - 'a', s[1] - '1'));
    c.vers = static_cast<std::int8_t>(faireCase(s[2] - 'a', s[3] - '1'));
    if (s.size() > 4)
        c.promotion = s[4] == 'q'   ? Type::Dame
                      : s[4] == 'r' ? Type::Tour
                      : s[4] == 'b' ? Type::Fou
                                    : Type::Cavalier;
    return c;
}
static Partie partie(const std::string& fen) {
    const auto p = Position::depuisFen(fen);
    if (!p) {
        std::cout << "FEN de test invalide : " << fen << std::endl;
        std::exit(2);
    }
    return Partie(*p);
}
static bool legal(const Partie& p, const std::string& s) {
    const auto& l = p.coupsLegaux();
    return std::find(l.begin(), l.end(), coup(s)) != l.end();
}
static bool jouerTous(Partie& p, std::initializer_list<const char*> coups) {
    for (auto s : coups)
        if (!p.jouer(coup(s))) return false;
    return true;
}
static int caseDe(const std::string& s) {
    return faireCase(s[0] - 'a', s[1] - '1');
}

static void testsPerft() {
    testerPerft("initiale", "rnbqkbnr/pppppppp/8/8/8/8/PPPPPPPP/RNBQKBNR w KQkq - 0 1",
                {20, 400, 8902, 197281});
    testerPerft("kiwipete", "r3k2r/p1ppqpb1/bn2pnp1/3PN3/1p2P3/2N2Q1p/PPPBBPPP/R3K2R w KQkq - 0 1",
                {48, 2039, 97862});
    testerPerft("position 3", "8/2p5/3p4/KP5r/1R3p1k/8/4P1P1/8 w - - 0 1", {14, 191, 2812, 43238});
    testerPerft("position 4", "r3k2r/Pppp1ppp/1b3nbN/nP6/BBP1P3/q4N2/Pp1P2PP/R2Q1RK1 w kq - 0 1",
                {6, 264, 9467});
    testerPerft("position 5", "rnbq1k1r/pp1Pbppp/2p5/8/2B5/8/PPP1NnPP/RNBQK2R w KQ - 1 8", {44, 1486, 62379});
}

static void testsRegles() {
    std::cout << "Roque\n";
    {
        Partie p = partie("r3k2r/8/8/8/8/8/8/R3K2R w KQkq - 0 1");
        verifier(legal(p, "e1g1") && legal(p, "e1c1"), "petit et grand roque possibles");
        p.jouer(coup("e1g1"));
        verifier(p.position().piece(caseDe("f1")).est(Type::Tour, Couleur::Blanc) &&
                     p.position().piece(caseDe("h1")).vide(),
                 "la tour passe de h1 à f1");
        verifier(!legal(p, "e8g8") && legal(p, "e8c8"), "roque interdit à travers une case attaquée (f8)");
        p.jouer(coup("e8c8"));
        verifier(p.position().piece(caseDe("d8")).est(Type::Tour, Couleur::Noir),
                 "grand roque noir : tour en d8");
        verifier(p.historique()[0].notation == "O-O" && p.historique()[1].notation == "O-O-O",
                 "notation du roque");
        verifier(!legal(partie("4k3/8/8/8/8/8/4r3/R3K2R w KQ - 0 1"), "e1g1"),
                 "roque interdit en étant en échec");
        verifier(legal(partie("1r2k3/8/8/8/8/8/8/R3K3 w Q - 0 1"), "e1c1"),
                 "grand roque permis si seule b1 est attaquée");
        Partie q = partie("r3k2r/8/8/8/8/8/8/R3K2R w KQkq - 0 1");
        jouerTous(q, {"h1h2", "a8b8", "h2h1", "b8a8"});
        verifier(!legal(q, "e1g1") && legal(q, "e1c1"), "droit perdu quand la tour a bougé");
        Partie r = partie("r3k2r/8/8/8/8/8/8/R3K2R w KQkq - 0 1");
        jouerTous(r, {"h1h8"});
        verifier(!legal(r, "e8g8"), "droit perdu quand la tour est prise");
    }

    std::cout << "Prise en passant\n";
    {
        Partie p;
        jouerTous(p, {"e2e4", "a7a6", "e4e5", "d7d5"});
        verifier(legal(p, "e5d6"), "possible juste après l'avance de deux cases");
        Partie q = p;
        q.jouer(coup("e5d6"));
        verifier(q.position().piece(caseDe("d5")).vide() &&
                     q.historique().back().capturee.est(Type::Pion, Couleur::Noir) &&
                     q.historique().back().notation == "exd6",
                 "le pion d5 est retiré, notation exd6");
        jouerTous(p, {"h2h3", "h7h6"});
        verifier(!legal(p, "e5d6"), "impossible un coup plus tard");
        Partie r = partie("8/8/8/8/k2Pp2R/8/8/3K4 b - d3 0 1");
        verifier(!legal(r, "e4d3"), "interdite si elle découvre un échec sur la rangée");
    }

    std::cout << "Promotion\n";
    {
        Partie p = partie("3r3k/2P5/8/8/8/8/8/K7 w - - 0 1");
        int n = 0;
        for (Coup c : p.coupsLegaux())
            n += c.promotion != Type::Vide;
        verifier(n == 8, "4 choix en avançant et 4 en prenant");
        verifier(!legal(p, "c7c8"), "promotion obligatoire");
        for (auto [s, t] : {std::pair{"c7c8q", Type::Dame},
                            {"c7c8r", Type::Tour},
                            {"c7c8b", Type::Fou},
                            {"c7c8n", Type::Cavalier}}) {
            Partie q = p;
            q.jouer(coup(s));
            verifier(q.position().piece(caseDe("c8")).est(t, Couleur::Blanc), std::string("promotion ") + s);
        }
        p.jouer(coup("c7d8q"));
        verifier(p.historique().back().notation == "cxd8=D+", "notation cxd8=D+");
    }

    std::cout << "Fins de partie\n";
    {
        Partie p;
        jouerTous(p, {"f2f3", "e7e5", "g2g4", "d8h4"});
        verifier(p.etat() == Etat::Mat && p.gagnant() == Couleur::Noir, "mat du lion : les Noirs gagnent");
        verifier(p.historique().back().notation == "Dh4#", "notation Dh4#");
        verifier(!p.jouer(coup("a2a3")), "aucun coup après la fin");
        p.annuler();
        verifier(!p.terminee() && !p.gagnant() && p.historique().size() == 3,
                 "annuler un mat relance la partie");
        verifier(partie("7k/5Q2/6K1/8/8/8/8/8 b - - 0 1").etat() == Etat::Pat, "pat");
        Partie cloue = partie("4r2k/8/8/8/8/8/4B3/4K3 w - - 0 1");
        verifier(!legal(cloue, "e2d3"), "une pièce clouée ne peut pas exposer son roi");

        Partie r;
        jouerTous(r, {"g1f3", "g8f6", "f3g1", "f6g8", "g1f3", "g8f6", "f3g1"});
        verifier(!r.terminee(), "deux répétitions : la partie continue");
        r.jouer(coup("f6g8"));
        verifier(r.etat() == Etat::Repetition && !r.gagnant(), "triple répétition");

        Partie longue = partie("k7/8/8/8/8/8/8/K6R w - - 0 1");
        std::mt19937 alea(7);
        int joues = 0;
        while (joues < 120) {
            auto coups = longue.coupsLegaux();
            std::shuffle(coups.begin(), coups.end(), alea);
            bool avance = false;
            for (Coup c : coups) {
                Position apres = longue.position();
                const bool prise = !apres.pieceCapturee(c).vide();
                apres.jouer(c);
                const bool dejaVue = std::any_of(longue.positions().begin(), longue.positions().end(),
                                                 [&](const Position& x) { return x.cle() == apres.cle(); });
                if (prise || dejaVue || !apres.aUnCoupLegal()) continue;
                avance = longue.jouer(c);
                break;
            }
            if (!avance) break;
            ++joues;
        }
        verifier(joues == 120 && !longue.terminee(),
                 "pas de nulle aux 50 coups (" + std::to_string(joues) + " demi-coups)");

        auto insuffisant = [](const char* f) { return partie(f).etat() == Etat::MaterielInsuffisant; };
        verifier(insuffisant("7k/8/8/8/8/8/8/K7 w - - 0 1"), "roi contre roi");
        verifier(insuffisant("7k/8/8/8/8/8/8/KN6 w - - 0 1"), "roi + cavalier contre roi");
        verifier(insuffisant("7k/8/8/8/8/8/8/KB6 w - - 0 1"), "roi + fou contre roi");
        verifier(insuffisant("5b1k/8/8/8/8/8/8/K1B5 w - - 0 1"), "fous de même couleur de case");
        verifier(!insuffisant("2b4k/8/8/8/8/8/8/K1B5 w - - 0 1"),
                 "fous de couleurs opposées : la partie continue");
        verifier(!insuffisant("7k/8/8/8/8/8/P7/K7 w - - 0 1"), "un pion suffit pour continuer");
        verifier(!insuffisant("7k/8/8/8/8/8/8/KNN5 w - - 0 1"), "deux cavaliers : la partie continue");

        Partie t;
        t.tempsEcoule(Couleur::Blanc);
        verifier(t.etat() == Etat::Temps && t.gagnant() == Couleur::Noir, "défaite au temps");
        Partie u = partie("7k/8/8/8/8/8/P7/K7 w - - 0 1");
        u.tempsEcoule(Couleur::Blanc);
        verifier(u.etat() == Etat::TempsNulle && !u.gagnant(), "temps écoulé contre un roi seul : nulle");
    }

    std::cout << "Notation et FEN\n";
    {
        Partie p = partie("k7/8/8/8/8/8/K7/R6R w - - 0 1");
        p.jouer(coup("a1d1"));
        verifier(p.historique().back().notation == "Tad1", "ambiguïté de colonne : Tad1");
        verifier(!Position::depuisFen("n'importe quoi") && !Position::depuisFen("8/8/8/8/8/8/8/8 w - - 0 1"),
                 "FEN invalides refusées");
    }
}

int main(int argc, char** argv) {
    const std::string groupe = argc > 1 ? argv[1] : "tout";
    if (groupe != "regles") testsPerft();
    if (groupe != "perft") testsRegles();
    std::cout << "\n" << total - echecsTests << "/" << total << " tests réussis\n";
    return echecsTests ? 1 : 0;
}
