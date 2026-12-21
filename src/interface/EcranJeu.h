#pragma once
#include "../moteur/Partie.h"
#include "../ia/Rythme.h"
#include "EcranMenu.h"
#include <array>
#include <atomic>
#include <future>
#include <random>

class EcranJeu {
public:
    enum class Demande { Rien, Menu };

    EcranJeu(Ressources& ressources, const Configuration& config, sf::Vector2f taille,
             const echecs::Position& depart = echecs::Position());
    ~EcranJeu();
    EcranJeu(const EcranJeu&) = delete;
    EcranJeu& operator=(const EcranJeu&) = delete;

    void redimensionner(sf::Vector2f taille);
    Demande traiter(const sf::Event& evenement);
    void mettreAJour(float secondes);
    void dessiner(sf::RenderTarget& cible) const;

    const echecs::Partie& partie() const { return partie_; }
    const std::vector<Bouton>& boutons() const { return boutons_; }
    const std::vector<Bouton>& boutonsModale() const { return boutonsModale_; }
    sf::Vector2f centreCase(int c) const;
    bool iaReflechit() const { return reflexion_.valid(); }
    double temps(echecs::Couleur c) const { return temps_[echecs::indice(c)]; }

private:
    enum class Modale { Aucune, Promotion, Confirmation, Fin };
    struct Animation {
        echecs::Piece piece;
        int de, vers;
        echecs::Piece capturee;
        int caseCapture;
        float avancement = 0.f;
        float duree = 0.2f;
    };

    void nouvellePartie();
    void disposer();
    void disposerModale();
    void refleter();
    Demande executer(int action);
    Demande demander(int action);
    int caseSous(sf::Vector2f point) const;
    bool humainPeutJouer() const;
    bool annulationPossible() const;
    bool penduleActive() const;
    bool destinationLegale(int vers) const;
    void appuyerPlateau(sf::Vector2f point);
    void relacherPlateau(sf::Vector2f point);
    void tenter(int vers, bool anime);
    void jouer(echecs::Coup coup, bool anime);
    void jouerCoupIA(echecs::Coup coup);
    void animerTour(echecs::Couleur couleur, echecs::Coup deplacement);
    void annuler();
    void apresChangement();
    void lancerIA();
    void arreterIA();

    void dessinerPlateau(sf::RenderTarget& cible) const;
    void dessinerPanneau(sf::RenderTarget& cible) const;
    void dessinerJoueur(sf::RenderTarget& cible, echecs::Couleur c, const sf::FloatRect& zone) const;
    void dessinerHistorique(sf::RenderTarget& cible) const;
    void dessinerModale(sf::RenderTarget& cible) const;
    static echecs::Type typePromotion(int action);
    Aligne alignementDebut() const { return ressources_.droiteAGauche() ? Aligne::Droite : Aligne::Gauche; }
    Aligne alignementFin() const { return ressources_.droiteAGauche() ? Aligne::Gauche : Aligne::Droite; }
    float depuisDebut(const sf::FloatRect& zone, float distance) const;
    std::string nomJoueur(echecs::Couleur c) const;
    std::string statut() const;
    float defilementMax() const;
    float hauteurEntete() const { return 32.f * echelle_; }
    float hauteurLigne() const { return 27.f * echelle_; }

    Ressources& ressources_;
    Configuration config_;
    echecs::Position depart_;
    echecs::Partie partie_;
    echecs::Couleur humain_ = echecs::Couleur::Blanc;
    bool retourne_ = false;

    std::array<double, 2> temps_{};
    std::vector<std::array<double, 2>> tempsAvant_;

    echecs::IA ia_;
    std::atomic<bool> arret_{false};
    std::future<echecs::ResultatIA> reflexion_;
    float dureeReflexion_ = 0.f;
    double delaiReflexion_ = 0.0;
    std::mt19937 alea_{std::random_device{}()};

    sf::Vector2f souris_{-1.f, -1.f}, pointPresse_;
    int selection_ = -1;
    bool pieceTenue_ = false, glisse_ = false, dejaSelectionnee_ = false;
    int presse_ = 0;
    std::vector<Animation> animations_;
    Modale modale_ = Modale::Aucune;
    int actionAConfirmer_ = 0;
    int promotionDe_ = -1, promotionVers_ = -1;
    float defilement_ = 0.f;

    sf::Vector2f taille_;
    float echelle_ = 1.f, cote_ = 80.f, cadre_ = 34.f;
    sf::Vector2f plateau_;
    sf::FloatRect zoneHaut_, zoneBas_, zoneHistorique_, zoneStatut_, zoneModale_;
    std::vector<Bouton> boutons_, boutonsModale_;
};
