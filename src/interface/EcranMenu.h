#pragma once
#include "../ia/IA.h"
#include "Dessin.h"
#include "Ressources.h"

enum class ChoixCouleur { Blancs, Noirs, Hasard };

struct Configuration {
    bool contreIA = true;
    echecs::Niveau niveau = echecs::Niveau::Moyen;
    ChoixCouleur couleur = ChoixCouleur::Blancs;
    int minutes = 0;
    int increment = 0;
};

class EcranMenu {
public:
    enum class Demande { Rien, Jouer, Quitter };

    explicit EcranMenu(Ressources& ressources) : ressources_(ressources) {}
    void redimensionner(sf::Vector2f taille);
    Demande traiter(const sf::Event& evenement);
    void dessiner(sf::RenderTarget& cible) const;

    const Configuration& configuration() const { return config_; }
    const std::vector<Bouton>& boutons() const { return boutons_; }

private:
    void disposer();
    void refleter();
    void dessinerPlateau(sf::RenderTarget& cible) const;
    Demande executer(int action);

    Ressources& ressources_;
    Configuration config_;
    sf::Vector2f taille_{1100.f, 720.f};
    sf::Vector2f souris_{-1.f, -1.f};
    float echelle_ = 1.f;
    sf::Vector2f titre_;
    float largeurPlateau_ = 0.f;
    std::vector<sf::FloatRect> pistes_;
    std::vector<Bouton> boutons_;
    std::vector<std::pair<std::string, sf::Vector2f>> etiquettes_;
    int presse_ = 0;
};
