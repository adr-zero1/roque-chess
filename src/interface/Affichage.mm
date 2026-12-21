#include "Affichage.h"
#import <AppKit/AppKit.h>
#include <algorithm>
#include <cmath>

void garderTailleLibre(sf::WindowHandle handle) {
    NSWindow* fenetre = (__bridge NSWindow*)handle;
    fenetre.accessibilitySubrole = NSAccessibilityDialogSubrole;
}

void centrerSurEcran(sf::WindowHandle handle, sf::Vector2u tailleMax) {
    NSWindow* fenetre = (__bridge NSWindow*)handle;
    const NSRect utile = (fenetre.screen ? fenetre.screen : [NSScreen mainScreen]).visibleFrame;
    const NSSize contenu = NSMakeSize(std::floor(std::min<CGFloat>(tailleMax.x, utile.size.width * 0.9)),
                                      std::floor(std::min<CGFloat>(tailleMax.y, utile.size.height * 0.88)));
    NSRect cadre = [fenetre frameRectForContentRect:NSMakeRect(0, 0, contenu.width, contenu.height)];
    cadre.origin.x = std::round(NSMidX(utile) - cadre.size.width / 2);
    cadre.origin.y = std::round(NSMidY(utile) - cadre.size.height / 2);
    [fenetre setFrame:cadre display:YES];
}

float activerPleineResolution(sf::WindowHandle handle) {
    NSWindow* fenetre = (__bridge NSWindow*)handle;
    NSView* vue = fenetre.contentView;
    for (NSView* v in fenetre.contentView.subviews)
        if ([v isKindOfClass:[NSOpenGLView class]]) vue = v;
    static CGFloat derniere = 0;
    const CGFloat echelle = fenetre.backingScaleFactor;
    if (!vue.wantsBestResolutionOpenGLSurface || echelle != derniere) {
        vue.wantsBestResolutionOpenGLSurface = YES;
        [[NSOpenGLContext currentContext] update];
        derniere = echelle;
    }
    return static_cast<float>(echelle);
}

sf::Vector2u tailleReelle(const sf::WindowBase& fenetre) {
    const NSSize taille = ((__bridge NSWindow*)fenetre.getNativeHandle()).contentView.bounds.size;
    return {static_cast<unsigned>(taille.width), static_cast<unsigned>(taille.height)};
}

sf::Vector2u tailleDisponible() {
    const NSRect cadre = [NSScreen mainScreen].visibleFrame;
    const CGFloat barreTitre = 32;
    return {static_cast<unsigned>(cadre.size.width), static_cast<unsigned>(cadre.size.height - barreTitre)};
}
