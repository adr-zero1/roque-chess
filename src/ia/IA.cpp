#include "IA.h"
#include <algorithm>
#include <cstdlib>
#include <cstring>

namespace echecs {
namespace {

constexpr int kInfini = 1'000'000;
constexpr int kMat = 100'000;
constexpr int kSeuilMat = kMat - 1000;
constexpr int kDistanceMax = 100;
constexpr int kValeur[7] = {0, 100, 320, 330, 500, 900, 0};
enum Borne : std::uint8_t { Exacte, Minimum, Maximum };

constexpr int kTables[7][64] = {
    {},
    {
          0,   0,   0,   0,   0,   0,   0,   0,
         50,  50,  50,  50,  50,  50,  50,  50,
         10,  10,  20,  30,  30,  20,  10,  10,
          5,   5,  10,  25,  25,  10,   5,   5,
          0,   0,   0,  20,  20,   0,   0,   0,
          5,  -5, -10,   0,   0, -10,  -5,   5,
          5,  10,  10, -20, -20,  10,  10,   5,
          0,   0,   0,   0,   0,   0,   0,   0,
    },
    {
        -50, -40, -30, -30, -30, -30, -40, -50,
        -40, -20,   0,   0,   0,   0, -20, -40,
        -30,   0,  10,  15,  15,  10,   0, -30,
        -30,   5,  15,  20,  20,  15,   5, -30,
        -30,   0,  15,  20,  20,  15,   0, -30,
        -30,   5,  10,  15,  15,  10,   5, -30,
        -40, -20,   0,   5,   5,   0, -20, -40,
        -50, -40, -30, -30, -30, -30, -40, -50,
    },
    {
        -20, -10, -10, -10, -10, -10, -10, -20,
        -10,   0,   0,   0,   0,   0,   0, -10,
        -10,   0,   5,  10,  10,   5,   0, -10,
        -10,   5,   5,  10,  10,   5,   5, -10,
        -10,   0,  10,  10,  10,  10,   0, -10,
        -10,  10,  10,  10,  10,  10,  10, -10,
        -10,   5,   0,   0,   0,   0,   5, -10,
        -20, -10, -10, -10, -10, -10, -10, -20,
    },
    {
          0,   0,   0,   0,   0,   0,   0,   0,
          5,  10,  10,  10,  10,  10,  10,   5,
         -5,   0,   0,   0,   0,   0,   0,  -5,
         -5,   0,   0,   0,   0,   0,   0,  -5,
         -5,   0,   0,   0,   0,   0,   0,  -5,
         -5,   0,   0,   0,   0,   0,   0,  -5,
         -5,   0,   0,   0,   0,   0,   0,  -5,
          0,   0,   0,   5,   5,   0,   0,   0,
    },
    {
        -20, -10, -10,  -5,  -5, -10, -10, -20,
        -10,   0,   0,   0,   0,   0,   0, -10,
        -10,   0,   5,   5,   5,   5,   0, -10,
         -5,   0,   5,   5,   5,   5,   0,  -5,
          0,   0,   5,   5,   5,   5,   0,  -5,
        -10,   5,   5,   5,   5,   5,   0, -10,
        -10,   0,   5,   0,   0,   0,   0, -10,
        -20, -10, -10,  -5,  -5, -10, -10, -20,
    },
    {
        -30, -40, -40, -50, -50, -40, -40, -30,
        -30, -40, -40, -50, -50, -40, -40, -30,
        -30, -40, -40, -50, -50, -40, -40, -30,
        -30, -40, -40, -50, -50, -40, -40, -30,
        -20, -30, -30, -40, -40, -30, -30, -20,
        -10, -20, -20, -20, -20, -20, -20, -10,
         20,  20,   0,   0,   0,   0,  20,  20,
         20,  30,  10,   0,   0,  10,  30,  20,
    },
};
constexpr int kRoiFinale[64] = {
    -50, -40, -30, -20, -20, -30, -40, -50,
    -30, -20, -10,   0,   0, -10, -20, -30,
    -30, -10,  20,  30,  30,  20, -10, -30,
    -30, -10,  30,  40,  40,  30, -10, -30,
    -30, -10,  30,  40,  40,  30, -10, -30,
    -30, -10,  20,  30,  30,  20, -10, -30,
    -30, -30,   0,   0,   0,   0, -30, -30,
    -50, -30, -30, -30, -30, -30, -30, -50,
};

int distanceCentre(int c) {
    const int x = colonneDe(c), y = rangeeDe(c);
    return std::max(3 - x, x - 4) + std::max(3 - y, y - 4);
}

int versTable(int score, int distance) {
    return score > kSeuilMat ? score + distance : score < -kSeuilMat ? score - distance : score;
}
int depuisTable(int score, int distance) {
    return score > kSeuilMat ? score - distance : score < -kSeuilMat ? score + distance : score;
}

}

int evaluer(const Position& p) {
    int score[2] = {0, 0}, materiel[2] = {0, 0}, fous[2] = {0, 0};
    int pions[2] = {0, 0};
    for (int c = 0; c < 64; ++c) {
        const Piece x = p.piece(c);
        if (x.vide() || x.type == Type::Roi) continue;
        const int i = indice(x.couleur);
        score[i] +=
            kValeur[indice(x.type)] + kTables[indice(x.type)][x.couleur == Couleur::Blanc ? c ^ 56 : c];
        if (x.type == Type::Pion)
            ++pions[i];
        else
            materiel[i] += kValeur[indice(x.type)];
        if (x.type == Type::Fou && ++fous[i] == 2) score[i] += 30;
    }
    const int phase = std::min(materiel[0] + materiel[1], 6000);
    for (int i = 0; i < 2; ++i) {
        const int c = i == 0 ? p.roi(Couleur::Blanc) ^ 56 : p.roi(Couleur::Noir);
        score[i] += (kTables[6][c] * phase + kRoiFinale[c] * (6000 - phase)) / 6000;
    }
    for (int i = 0; i < 2; ++i) {
        const int j = 1 - i;
        if (materiel[j] == 0 && pions[j] == 0 && materiel[i] >= 500) {
            const int moi = p.roi(static_cast<Couleur>(i)), lui = p.roi(static_cast<Couleur>(j));
            const int ecart =
                std::abs(colonneDe(moi) - colonneDe(lui)) + std::abs(rangeeDe(moi) - rangeeDe(lui));
            score[i] += 15 * distanceCentre(lui) + 6 * (14 - ecart);
        }
    }
    const int total = score[0] - score[1];
    return p.trait() == Couleur::Blanc ? total : -total;
}

IA::IA() : table_(1u << 20), alea_(std::random_device{}()) {}

bool IA::interrompu() {
    if (!stop_ && (noeuds_ & 1023) == 0)
        stop_ = arret_->load() || std::chrono::steady_clock::now() >= limite_;
    return stop_;
}

void IA::trier(const Position& p, ListeCoups& liste, Coup prioritaire, int distance) const {
    std::array<int, 256> notes;
    for (int i = 0; i < liste.taille; ++i) {
        const Coup c = liste.coups[i];
        const Piece prise = p.pieceCapturee(c);
        int note = 0;
        if (c == prioritaire)
            note = 10'000'000;
        else if (!prise.vide() || c.promotion != Type::Vide)
            note = 5'000'000 + 10 * (kValeur[indice(prise.type)] + kValeur[indice(c.promotion)]) -
                   kValeur[indice(p.piece(c.de).type)] / 10;
        else if (c == tueurs_[distance][0])
            note = 4'000'001;
        else if (c == tueurs_[distance][1])
            note = 4'000'000;
        else
            note = std::min(histoire_[indice(p.trait())][c.de][c.vers], 3'999'999);
        int j = i;
        for (; j > 0 && notes[j - 1] < note; --j) {
            notes[j] = notes[j - 1];
            liste.coups[j] = liste.coups[j - 1];
        }
        notes[j] = note;
        liste.coups[j] = c;
    }
}

int IA::calme(const Position& p, int alpha, int beta) {
    ++noeuds_;
    if (interrompu()) return 0;
    const int base = evaluer(p);
    if (base >= beta) return base;
    alpha = std::max(alpha, base);
    int meilleur = base;
    ListeCoups liste;
    p.genererPseudo(liste, true);
    trier(p, liste, {}, kDistanceMax);
    for (Coup c : liste) {
        Position q = p;
        q.jouer(c);
        if (q.estAttaquee(q.roi(p.trait()), q.trait())) continue;
        const int score = -calme(q, -beta, -alpha);
        if (stop_) return 0;
        meilleur = std::max(meilleur, score);
        alpha = std::max(alpha, score);
        if (alpha >= beta) break;
    }
    return meilleur;
}

int IA::alphaBeta(const Position& p, int alpha, int beta, int profondeur, int distance) {
    ++noeuds_;
    if (interrompu()) return 0;
    if (p.materielInsuffisant()) return 0;
    if (std::find(vues_.begin(), vues_.end(), p.cle()) != vues_.end()) return 0;
    if (distance >= kDistanceMax) return evaluer(p);

    const bool echec = p.enEchec();
    if (echec) ++profondeur;
    if (profondeur <= 0) return calme(p, alpha, beta);

    Entree& entree = table_[p.cle() & (table_.size() - 1)];
    Coup prioritaire;
    if (entree.cle == p.cle()) {
        prioritaire = entree.coup;
        if (entree.profondeur >= profondeur) {
            const int s = depuisTable(entree.score, distance);
            if (entree.borne == Exacte || (entree.borne == Minimum && s >= beta) ||
                (entree.borne == Maximum && s <= alpha))
                return s;
        }
    }

    ListeCoups liste;
    p.genererPseudo(liste);
    trier(p, liste, prioritaire, distance);
    const int alphaDepart = alpha;
    int meilleur = -kInfini;
    Coup meilleurCoup;
    vues_.push_back(p.cle());
    for (Coup c : liste) {
        Position q = p;
        q.jouer(c);
        if (q.estAttaquee(q.roi(p.trait()), q.trait())) continue;
        const int score = -alphaBeta(q, -beta, -alpha, profondeur - 1, distance + 1);
        if (stop_) break;
        if (score > meilleur) {
            meilleur = score;
            meilleurCoup = c;
        }
        alpha = std::max(alpha, score);
        if (alpha >= beta) {
            if (p.pieceCapturee(c).vide()) {
                if (!(c == tueurs_[distance][0])) {
                    tueurs_[distance][1] = tueurs_[distance][0];
                    tueurs_[distance][0] = c;
                }
                histoire_[indice(p.trait())][c.de][c.vers] += profondeur * profondeur;
            }
            break;
        }
    }
    vues_.pop_back();
    if (stop_) return 0;
    if (!meilleurCoup.valide()) return echec ? -kMat + distance : 0;

    entree.cle = p.cle();
    entree.score = versTable(meilleur, distance);
    entree.coup = meilleurCoup;
    entree.profondeur = static_cast<std::int8_t>(std::min(profondeur, 127));
    entree.borne = meilleur >= beta ? Minimum : meilleur > alphaDepart ? Exacte : Maximum;
    return meilleur;
}

ResultatIA IA::chercher(const std::vector<Position>& historique, Niveau niveau,
                        const std::atomic<bool>& arret, int tempsMaxMs) {
    const Position& racine = historique.back();
    std::vector<Coup> coups = racine.coupsLegaux();
    ResultatIA resultat;
    if (coups.empty()) return resultat;

    arret_ = &arret;
    stop_ = false;
    noeuds_ = 0;
    limite_ = std::chrono::steady_clock::now() + std::chrono::milliseconds(tempsMaxMs);
    std::fill(table_.begin(), table_.end(), Entree{});
    std::memset(histoire_, 0, sizeof histoire_);
    for (auto& t : tueurs_)
        t[0] = t[1] = Coup{};
    vues_.clear();
    for (const Position& p : historique)
        vues_.push_back(p.cle());

    std::shuffle(coups.begin(), coups.end(), alea_);
    resultat.coup = coups.front();

    const int profondeurMax = niveau == Niveau::Facile ? 1 : niveau == Niveau::Moyen ? 3 : 64;
    const int bruitMax = niveau == Niveau::Facile ? 120 : niveau == Niveau::Moyen ? 15 : 0;
    std::vector<int> bruit(coups.size(), 0);
    if (bruitMax)
        for (int& b : bruit)
            b = std::uniform_int_distribution<int>(0, bruitMax)(alea_);

    for (int profondeur = 1; profondeur <= profondeurMax; ++profondeur) {
        int alpha = -kInfini;
        std::size_t meilleur = 0;
        for (std::size_t i = 0; i < coups.size(); ++i) {
            Position q = racine;
            q.jouer(coups[i]);
            const int score =
                -alphaBeta(q, -kInfini, bruitMax ? kInfini : -alpha, profondeur - 1, 1) + bruit[i];
            if (stop_) break;
            if (score > alpha) {
                alpha = score;
                meilleur = i;
                resultat = {coups[i], score, profondeur, 0};
            }
        }
        if (stop_) break;
        std::rotate(coups.begin(), coups.begin() + meilleur, coups.begin() + meilleur + 1);
        std::rotate(bruit.begin(), bruit.begin() + meilleur, bruit.begin() + meilleur + 1);
        if (std::abs(alpha) > kSeuilMat || coups.size() == 1) break;
    }
    resultat.noeuds = noeuds_;
    return resultat;
}

}
