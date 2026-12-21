import sys
from pathlib import Path

import numpy as np
from PIL import Image, ImageFilter

ASSETS = Path(sys.argv[1] if len(sys.argv) > 1 else "assets")
TAILLE = 1024


def bruit(alea, largeur, hauteur):
    petit = alea.random((hauteur, largeur)).astype(np.float32)
    image = Image.fromarray(petit).resize((TAILLE, TAILLE), Image.BICUBIC)
    return np.asarray(image) - 0.5


def bois(graine, sombre, clair, cernes, contraste):
    alea = np.random.default_rng(graine)
    x = np.linspace(0, 1, TAILLE, dtype=np.float32)[None, :].repeat(TAILLE, 0)
    deformation = 0.16 * bruit(alea, 5, 3) + 0.05 * bruit(alea, 14, 5)
    phase = (x + deformation) * cernes
    veines = np.abs((phase % 1.0) - 0.5) * 2
    veines = veines ** 1.7
    fibres = 0.5 * bruit(alea, 420, 12) + 0.35 * bruit(alea, 900, 30)
    nuages = 0.7 * bruit(alea, 6, 4)
    valeur = 0.5 + contraste * (veines - 0.4) + 0.30 * fibres + 0.30 * nuages
    pores = bruit(alea, 700, 60) > 0.46
    valeur = np.clip(valeur - 0.16 * pores, 0, 1)[..., None]
    couleur = np.array(sombre) * (1 - valeur) + np.array(clair) * valeur
    return Image.fromarray(couleur.astype(np.uint8)).filter(ImageFilter.GaussianBlur(0.6))


def feutre(graine):
    alea = np.random.default_rng(graine)
    fin = alea.random((256, 256))
    grain = np.asarray(Image.fromarray((fin * 255).astype(np.uint8)).filter(ImageFilter.GaussianBlur(0.7)), dtype=np.float32)
    grain = (grain - grain.mean()) / grain.std()
    alpha = np.clip(np.abs(grain) * 7, 0, 26).astype(np.uint8)
    gris = np.where(grain > 0, 255, 0).astype(np.uint8)
    return Image.fromarray(np.dstack([gris, gris, gris, alpha]), "RGBA")


def ombre(piece):
    alpha = Image.open(ASSETS / "pieces" / f"w{piece}.png").convert("RGBA").getchannel("A").resize((256, 256), Image.LANCZOS)
    flou = alpha.filter(ImageFilter.GaussianBlur(9))
    noir = Image.new("RGBA", (256, 256), (18, 9, 4, 0))
    noir.putalpha(flou)
    return noir


dossier = ASSETS / "textures"
dossier.mkdir(parents=True, exist_ok=True)
bois(11, (205, 164, 112), (240, 212, 166), 7, 0.34).save(dossier / "bois_clair.png")
bois(29, (104, 62, 38), (158, 102, 66), 9, 0.36).save(dossier / "bois_sombre.png")
feutre(5).save(dossier / "feutre.png")
for lettre in "PNBRQK":
    ombre(lettre).save(dossier / f"ombre_{lettre}.png")
