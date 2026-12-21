#include "../src/ia/IA.h"
#include "../src/ia/Rythme.h"
#include "../src/moteur/Partie.h"
#include <algorithm>
#include <iostream>
#include <random>
#include <thread>

using namespace echecs;
static int rates = 0;
static void verifier(bool ok, const std::string& nom) {
    if (!ok) ++rates;
    std::cout << (ok ? "  [OK]    " : "  [ECHEC] ") << nom << std::endl;
}
static const std::atomic<bool> jamais{false};
static std::string nom(Coup c) {
    return nomCase(c.de) + nomCase(c.vers);
}

static void tactique() {
    IA ia;
    auto meilleur = [&](const char* fen, Niveau n, int ms = 1000) {
        return ia.chercher({*Position::depuisFen(fen)}, n, jamais, ms);
    };
    for (Niveau n : {Niveau::Facile, Niveau::Moyen, Niveau::Difficile})
        verifier(nom(meilleur("6k1/5ppp/8/8/8/8/5PPP/R5K1 w - - 0 1", n).coup) == "a1a8",
                 "mat en 1 du couloir");
    verifier(meilleur("7k/8/8/8/8/8/R7/1R4K1 w - - 0 1", Niveau::Difficile).score > 99'000,
             "mat des deux tours trouvé");
    verifier(nom(meilleur("4k3/8/8/3q4/8/8/8/3RK3 w - - 0 1", Niveau::Moyen).coup) == "d1d5",
             "prend une dame non défendue");
    const auto pat = Partie(*Position::depuisFen("7k/8/6K1/8/8/8/8/5Q2 w - - 0 1"));
    Partie p = pat;
    p.jouer(ia.chercher(p.positions(), Niveau::Difficile, jamais, 500).coup);
    verifier(p.etat() == Etat::Mat, "préfère le mat au pat");

    const auto r = ia.chercher({Position()}, Niveau::Difficile, jamais, 2500);
    std::cout << "  info : profondeur " << r.profondeur << ", " << r.noeuds << " positions en 2,5 s\n";
    verifier(r.profondeur >= 5, "atteint au moins la profondeur 5 en 2,5 s");

    std::atomic<bool> arret{false};
    std::thread t([&] { ia.chercher({Position()}, Niveau::Difficile, arret, 60'000); });
    std::this_thread::sleep_for(std::chrono::milliseconds(200));
    const auto debut = std::chrono::steady_clock::now();
    arret = true;
    t.join();
    const auto ms =
        std::chrono::duration_cast<std::chrono::milliseconds>(std::chrono::steady_clock::now() - debut)
            .count();
    verifier(ms < 100, "s'arrête vite quand on le demande (" + std::to_string(ms) + " ms)");
}

static Partie jouerPartie(const Position& depart, Niveau blancs, Niveau noirs, int ms, int maxCoups) {
    IA ia;
    Partie p(depart);
    for (int i = 0; i < maxCoups && !p.terminee(); ++i) {
        const auto r =
            ia.chercher(p.positions(), p.position().trait() == Couleur::Blanc ? blancs : noirs, jamais, ms);
        if (!p.jouer(r.coup)) {
            verifier(false, "coup illégal proposé : " + nom(r.coup));
            break;
        }
    }
    return p;
}
static void finale() {
    for (const char* fen : {"8/8/8/4k3/8/8/8/KQ6 w - - 0 1", "8/8/8/4k3/8/8/8/KR6 w - - 0 1"}) {
        const Partie p = jouerPartie(*Position::depuisFen(fen), Niveau::Difficile, Niveau::Moyen, 250, 120);
        verifier(p.etat() == Etat::Mat, std::string("mate un roi seul : ") + fen + " (" +
                                            std::to_string(p.historique().size()) + " demi-coups)");
    }
}
static void match(Niveau fort, Niveau faible, const std::string& titre, int parties) {
    double points = 0;
    for (int i = 0; i < parties; ++i) {
        const Couleur moi = i % 2 ? Couleur::Noir : Couleur::Blanc;
        const Partie p = jouerPartie(Position(), moi == Couleur::Blanc ? fort : faible,
                                     moi == Couleur::Blanc ? faible : fort, 100, 300);
        points += p.gagnant() ? (*p.gagnant() == moi ? 1.0 : 0.0) : 0.5;
    }
    verifier(points >= 0.75 * parties,
             titre + " : " + std::to_string(points).substr(0, 3) + "/" + std::to_string(parties));
}

static void rythme() {
    std::mt19937 alea(4);
    double minimum = 100.0, maximum = 0.0, somme = 0.0;
    for (int i = 0; i < 2000; ++i) {
        const double d = delaiReflexion({0, 0, 0.0, 20, 30}, alea);
        minimum = std::min(minimum, d);
        maximum = std::max(maximum, d);
        somme += d / 2000.0;
    }
    std::cout << "  info : sans limite, " << minimum << " à " << maximum << " s, moyenne " << somme << " s\n";
    verifier(minimum > 1.5 && maximum < 4.5, "réflexion ni trop rapide ni trop lente sans limite");

    for (const auto& [minutes, increment] :
         {std::pair{1, 0}, {1, 1}, {2, 1}, {3, 0}, {3, 2}, {5, 0}, {10, 0}, {15, 10}, {30, 0}}) {
        double pire = 1e9, premiers = 0.0;
        for (int partie = 0; partie < 200; ++partie) {
            double restant = minutes * 60.0;
            for (int coup = 0; coup < 120; ++coup) {
                const double d = delaiReflexion({minutes, increment, restant, 2 * coup, 30}, alea);
                if (coup >= 3 && coup < 13) premiers += d / 2000.0;
                restant -= d + 0.03;
                if (restant <= 0.0) break;
                restant += increment;
            }
            pire = std::min(pire, restant);
        }
        verifier(pire > 0.0, std::to_string(minutes) + "|" + std::to_string(increment) +
                                 " : ne perd pas au temps en 120 coups (reste " +
                                 std::to_string(pire).substr(0, 5) + " s, " +
                                 std::to_string(premiers).substr(0, 4) + " s par coup au début)");
    }
}

int main(int argc, char** argv) {
    const std::string g = argc > 1 ? argv[1] : "tout";
    if (g == "tout" || g == "rythme") rythme();
    if (g == "tout" || g == "tactique") tactique();
    if (g == "tout" || g == "finale") finale();
    if (g == "tout" || g == "match1") match(Niveau::Moyen, Niveau::Facile, "moyen contre facile", 4);
    if (g == "tout" || g == "match3") match(Niveau::Difficile, Niveau::Facile, "difficile contre facile", 2);
    for (const char* moitie : {"match2a", "match2b"})
        if (g == "tout" || g == moitie) match(Niveau::Difficile, Niveau::Moyen, "difficile contre moyen", 2);
    return rates ? 1 : 0;
}
