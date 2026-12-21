#include "Ressources.h"
#include <algorithm>
#include <cmath>
#include <filesystem>
#include <stdexcept>
#include <utility>

namespace {

constexpr unsigned kFrequence = 44100;

struct Couche {
    const char* fichier;
    float debut;
    float volume;
    float hauteur;
};

std::filesystem::path dossierAssets() {
    for (const std::filesystem::path d : {DOSSIER_ASSETS, "assets", "../assets"})
        if (std::filesystem::exists(d / "pieces")) return d;
    throw std::runtime_error("Dossier « assets » introuvable. Lancez le jeu depuis le dossier du projet.");
}

sf::SoundBuffer melanger(const std::filesystem::path& dossier, const std::vector<Couche>& couches) {
    std::vector<float> melange;
    for (const Couche& c : couches) {
        sf::SoundBuffer source;
        if (!source.loadFromFile(dossier / c.fichier))
            throw std::runtime_error(std::string("Son illisible : ") + c.fichier);
        const std::int16_t* e = source.getSamples();
        const std::size_t canaux = source.getChannelCount(), n = source.getSampleCount() / canaux;
        const float pas = c.hauteur * source.getSampleRate() / kFrequence;
        const auto debut = static_cast<std::size_t>(c.debut * kFrequence);
        const auto duree = static_cast<std::size_t>((n - 1) / pas);
        melange.resize(std::max(melange.size(), debut + duree), 0.f);
        for (std::size_t i = 0; i < duree; ++i) {
            const float x = i * pas;
            const auto k = static_cast<std::size_t>(x);
            const float suivant = k + 1 < n ? e[(k + 1) * canaux] : 0.f;
            melange[debut + i] += c.volume * std::lerp(static_cast<float>(e[k * canaux]), suivant, x - k);
        }
    }
    std::vector<std::int16_t> pcm(melange.size());
    std::transform(melange.begin(), melange.end(), pcm.begin(),
                   [](float v) { return static_cast<std::int16_t>(std::clamp(v, -32000.f, 32000.f)); });
    sf::SoundBuffer resultat;
    if (!resultat.loadFromSamples(pcm.data(), pcm.size(), 1, kFrequence, {sf::SoundChannel::Mono}))
        throw std::runtime_error("Préparation des sons impossible");
    return resultat;
}

}

Ressources::Ressources() {
    const auto dossier = dossierAssets();
    const auto police = [&](Police& p, const char* latine, const char* arabe) {
        for (const auto& [fonte, nom] : {std::pair{&p.latine, latine}, std::pair{&p.arabe, arabe}})
            if (!fonte->openFromFile(dossier / "polices" / nom))
                throw std::runtime_error(std::string("Police illisible : ") + nom);
    };
    const auto image = [&](sf::Texture& t, const std::string& nom, bool reduite) {
        if (!t.loadFromFile(dossier / nom)) throw std::runtime_error("Image illisible : " + nom);
        t.setSmooth(true);
        if (reduite) (void)t.generateMipmap();
    };
    police(normale_, "Lato-Regular.ttf", "Almarai-Regular.ttf");
    police(grasse_, "Lato-Bold.ttf", "Almarai-Bold.ttf");
    police(titre_, "Marcellus-Regular.ttf", "Amiri-Regular.ttf");

    const std::string couleurs = "wb", types = "PNBRQK";
    for (int t = 0; t < 6; ++t) {
        for (int c = 0; c < 2; ++c)
            image(pieces_[c][t], std::string("pieces/") + couleurs[c] + types[t] + ".png", true);
        image(ombres_[t], std::string("textures/ombre_") + types[t] + ".png", true);
    }
    image(boisClair_, "textures/bois_clair.png", true);
    image(boisSombre_, "textures/bois_sombre.png", true);
    image(feutre_, "textures/feutre.png", false);
    boisSombre_.setRepeated(true);
    feutre_.setRepeated(true);

    const auto sons = dossier / "sons";
    const auto ajouter = [&](Son son, const std::vector<Couche>& couches) {
        tampons_[static_cast<std::size_t>(son)].push_back(melanger(sons, couches));
    };
    for (const char* pose : {"pose_1.ogg", "pose_2.ogg", "pose_3.ogg"})
        ajouter(Son::Deplacement, {{pose, 0.f, 0.75f, 1.f}});
    ajouter(Son::Capture, {{"pose_2.ogg", 0.f, 0.6f, 1.12f}, {"prise_1.ogg", 0.055f, 0.8f, 1.1f}});
    ajouter(Son::Capture, {{"pose_3.ogg", 0.f, 0.6f, 1.08f}, {"prise_2.ogg", 0.06f, 0.8f, 1.05f}});
    ajouter(Son::Echec, {{"pose_1.ogg", 0.f, 0.75f, 1.f}, {"echec.ogg", 0.05f, 0.22f, 2.f}});
    ajouter(
        Son::Fin,
        {{"prise_1.ogg", 0.f, 0.7f, 1.f}, {"echec.ogg", 0.12f, 0.24f, 1.5f}, {"fin.ogg", 0.42f, 0.4f, 1.f}});
    for (std::size_t i = 0; i < tampons_.size(); ++i)
        for (const sf::SoundBuffer& t : tampons_[i])
            sons_[i].emplace_back(t);
}

sf::Image Ressources::icone() const {
    return pieces_[0][echecs::indice(echecs::Type::Cavalier) - 1].copyToImage();
}

void Ressources::dessinerPiece(sf::RenderTarget& cible, echecs::Piece piece, sf::Vector2f centre,
                               float taille, std::uint8_t opacite, float hauteurOmbre) const {
    if (piece.vide()) return;
    const int type = echecs::indice(piece.type) - 1;
    const auto poser = [&](const sf::Texture& texture, sf::Vector2f milieu, sf::Color teinte) {
        sf::Sprite sprite(texture);
        const sf::Vector2f dimensions(texture.getSize());
        sprite.setScale({taille / dimensions.x, taille / dimensions.y});
        sprite.setPosition(milieu - sf::Vector2f{taille / 2.f, taille / 2.f});
        sprite.setColor(teinte);
        cible.draw(sprite);
    };
    if (hauteurOmbre > 0.f)
        poser(ombres_[type], centre + sf::Vector2f{0.6f, 1.f} * hauteurOmbre * taille,
              {255, 255, 255, static_cast<std::uint8_t>(opacite * 0.8f)});
    poser(pieces_[echecs::indice(piece.couleur)][type], centre, {255, 255, 255, opacite});
}

void Ressources::dessinerCadre(sf::RenderTarget& cible, const sf::FloatRect& zone, float epaisseur) const {
    dessinerOmbre(cible, zone, epaisseur * 0.1f, epaisseur * 0.9f);
    sf::RectangleShape bois(zone.size);
    bois.setPosition(zone.position);
    bois.setTexture(&boisSombre_);
    bois.setTextureRect({{40, 90}, {900, 900}});
    bois.setFillColor({132, 112, 104});
    cible.draw(bois);
    const float trait = std::max(1.f, epaisseur * 0.05f);
    sf::RectangleShape arete;
    const auto tracer = [&](sf::Vector2f position, sf::Vector2f dimension, sf::Color couleur) {
        arete.setPosition(position);
        arete.setSize(dimension);
        arete.setFillColor(couleur);
        cible.draw(arete);
    };
    const sf::Vector2f o = zone.position, d = zone.size;
    tracer(o, {d.x, trait}, {255, 226, 180, 90});
    tracer(o, {trait, d.y}, {255, 226, 180, 50});
    tracer({o.x, o.y + d.y - trait}, {d.x, trait}, {0, 0, 0, 120});
    tracer({o.x + d.x - trait, o.y}, {trait, d.y}, {0, 0, 0, 90});
    const float filet = std::max(1.f, epaisseur * 0.07f);
    const sf::Vector2f interieur{epaisseur - filet, epaisseur - filet};
    tracer(o + interieur, d - interieur * 2.f, {196, 152, 82});
}

void Ressources::dessinerCase(sf::RenderTarget& cible, int c, sf::Vector2f position, float cote) const {
    constexpr int kMorceau = 260;
    const bool claire = (echecs::colonneDe(c) + echecs::rangeeDe(c)) % 2 != 0;
    const int etendue = 1024 - kMorceau;
    sf::Sprite sprite(claire ? boisClair_ : boisSombre_,
                      {{(c * 397 + 131) % etendue, (c * 613 + 47) % etendue}, {kMorceau, kMorceau}});
    sprite.setPosition(position);
    sprite.setScale({cote / kMorceau, cote / kMorceau});
    cible.draw(sprite);
}

void Ressources::jouer(Son son) {
    auto& variantes = sons_[static_cast<std::size_t>(son)];
    if (muet_ || variantes.empty()) return;
    sf::Sound& s = variantes[alea_() % variantes.size()];
    if (son == Son::Deplacement || son == Son::Capture)
        s.setPitch(std::uniform_real_distribution<float>(0.95f, 1.05f)(alea_));
    s.play();
}
