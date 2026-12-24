#!/usr/bin/env python3
"""L'icona di Officina: chiave inglese e cacciavite in croce, dallo stesso modello dell'emblema degli obiettivi.

Ogni misura si rende per conto suo. Da 128 in su si ingrandisce a pixel interi, perché restino pixel; a 16 e 24 il
bordo si mangerebbe gli attrezzi, e si media una resa più grande, schiarita.
    python3 strumenti/pacchetti/icona.py        riscrive officina.ico e icone/officina-NN.png
"""
import pathlib, sys

QUI = pathlib.Path(__file__).resolve().parent
sys.path.insert(0, str(QUI.parent))
from PIL import Image, ImageEnhance
import obiettivi052 as ob

ARNESI, BRONZO, STRISCE = 88, 1, 11                         # l'emblema, il metallo del bordo, il fondo da cantiere
RESE, INTERE, MEDIE = (32, 48, 64), ((128, 64, 2), (256, 64, 4)), ((16, 64), (24, 48))


def main():
    v = {n: Image.fromarray(ob.icona(BRONZO, STRISCE, ob.emblemi(n, (ARNESI,))[ARNESI])) for n in RESE}
    for n, da, k in INTERE: v[n] = v[da].resize((da * k, da * k), Image.Resampling.NEAREST)
    for n, da in MEDIE:
        q = v[da].resize((n, n), Image.Resampling.BOX)
        c, a = ImageEnhance.Brightness(q.convert('RGB')).enhance(1.35), q.getchannel('A').point(lambda x: 255 if x > 110 else 0)
        v[n] = Image.merge('RGBA', (*ImageEnhance.Color(c).enhance(1.15).split(), a))
    (QUI / 'icone').mkdir(exist_ok=True)
    for n, q in v.items(): q.save(QUI / 'icone' / f'officina-{n}.png', optimize=True)
    v[256].save(QUI / 'officina.ico', sizes=[(n, n) for n in v], append_images=[v[n] for n in v if n != 256])
    print(sorted(Image.open(QUI / 'officina.ico').info['sizes']))


main()
