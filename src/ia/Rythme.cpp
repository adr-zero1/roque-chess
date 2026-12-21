#include "Rythme.h"
#include <algorithm>

namespace echecs {

double delaiReflexion(const SituationPendule& s, std::mt19937& alea) {
    const bool limitee = s.minutes > 0;
    const double plafond = !limitee || s.minutes >= 10 ? 2.8 : s.minutes >= 3 ? 2.0 : 1.2;
    double delai = limitee ? std::min(plafond, s.restant / 40.0 + 0.5 * s.increment) : plafond;
    delai *= std::uniform_real_distribution<double>(0.65, 1.45)(alea);
    if (s.demiCoups < 6) delai *= 0.6;
    if (s.coupsPossibles == 1) delai *= 0.5;
    return limitee ? std::min(delai, s.restant / 10.0) : delai;
}

}
