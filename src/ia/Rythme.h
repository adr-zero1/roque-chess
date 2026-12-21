#pragma once
#include <random>

namespace echecs {

struct SituationPendule {
    int minutes = 0;
    int increment = 0;
    double restant = 0.0;
    int demiCoups = 0;
    int coupsPossibles = 0;
};

double delaiReflexion(const SituationPendule& situation, std::mt19937& alea);

}
