#pragma once
#include "../moteur/Position.h"
#include <array>
#include <atomic>
#include <chrono>
#include <random>
#include <vector>

namespace echecs {

enum class Niveau { Facile, Moyen, Difficile };

struct ResultatIA {
    Coup coup;
    int score = 0;
    int profondeur = 0;
    std::uint64_t noeuds = 0;
};

class IA {
public:
    IA();
    ResultatIA chercher(const std::vector<Position>& historique, Niveau niveau,
                        const std::atomic<bool>& arret, int tempsMaxMs = 2500);

private:
    struct Entree {
        std::uint64_t cle = 0;
        std::int32_t score = 0;
        Coup coup;
        std::int8_t profondeur = -1;
        std::uint8_t borne = 0;
    };

    int alphaBeta(const Position& p, int alpha, int beta, int profondeur, int distance);
    int calme(const Position& p, int alpha, int beta);
    void trier(const Position& p, ListeCoups& liste, Coup prioritaire, int distance) const;
    bool interrompu();

    std::vector<Entree> table_;
    std::vector<std::uint64_t> vues_;
    Coup tueurs_[128][2];
    int histoire_[2][64][64];
    std::mt19937 alea_;
    const std::atomic<bool>* arret_ = nullptr;
    std::chrono::steady_clock::time_point limite_;
    std::uint64_t noeuds_ = 0;
    bool stop_ = false;
};

int evaluer(const Position& p);

}
