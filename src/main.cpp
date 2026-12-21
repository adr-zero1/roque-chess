#include "interface/Fenetre.h"
#include <iostream>

int main() {
    try {
        Fenetre fenetre;
        while (fenetre.ouverte())
            fenetre.uneImage();
    } catch (const std::exception& e) {
        std::cerr << "Erreur : " << e.what() << "\n";
        return 1;
    }
    return 0;
}
