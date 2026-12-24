#!/usr/bin/env python3
"""Cerca le chiamate in cui più di un argomento pesca numeri a caso.

Il C++ non dice in che ordine si calcolano gli argomenti di una chiamata: GCC va da destra a sinistra, clang da sinistra
a destra. Se due argomenti pescano dallo stesso generatore, lo stesso seme dà livelli diversi su Linux e su Windows.
Fra graffe l'ordine è sempre quello scritto, e lì non c'è niente da cercare.

    python3 strumenti/ordine_caso.py            elenca i punti; esce con 1 se ce ne sono
"""
import pathlib, re, sys

RADICE = pathlib.Path(__file__).resolve().parent.parent / 'engine'
DIRETTE = {'fino', 'uno', 'fra', 'intero'}                 # solo come metodi: d.fra(…), non fra(…)
INNOCUE = {'mappa', 'arma', 'mia', 'conto', 'durata', 'misura', 'riserva', 'adatto', 'lungo', 'q'}      # omonime di altre che pescano
PAROLA = re.compile(r'[A-Za-z_]\w*')
NON_CHIAMATE = {'if', 'while', 'for', 'switch', 'return', 'sizeof', 'catch', 'decltype', 'alignof', 'noexcept', 'static_assert', 'constexpr', 'else', 'do', 'co_return'}


def spoglia(t):
    """Toglie commenti e testi fra virgolette, senza spostare niente."""
    vuoto = lambda m: re.sub(r'[^\n]', ' ', m.group(0))
    return re.sub(r'//[^\n]*|/\*.*?\*/|"(?:\\.|[^"\\\n])*"|(?<![0-9A-Za-z])\'(?:\\.|[^\'\\\n])\'', vuoto, t, flags=re.S)


def coppie(t):
    """Per ogni parentesi aperta, dove si chiude."""
    pila, fine = [], {}
    for i, c in enumerate(t):
        if c in '([{': pila.append(i)
        elif c in ')]}' and pila: fine[pila.pop()] = i
    return fine


def pesca(t, nomi):
    """Le chiamate a funzioni che pescano, in un pezzo di testo; il corpo di una lambda non conta: gira dopo."""
    v = []
    for m in PAROLA.finditer(t):
        k = m.end()
        while k < len(t) and t[k] in ' \n': k += 1
        if k < len(t) and t[k] == '(' and m.group(0) in nomi and not (m.group(0) in DIRETTE and t[m.start() - 1:m.start()] != '.'): v.append(m.group(0))
    return v


def senza_lambda(t):
    fine, via = coppie(t), []
    for m in re.finditer(r'\[[^\[\]]*\]\s*(\([^()]*\))?\s*(mutable)?\s*(->\s*[\w:<>]+)?\s*\{', t):
        a = m.end() - 1
        if a in fine: via.append((a, fine[a]))
    for a, b in via: t = t[:a + 1] + ' ' * (b - a - 1) + t[b:]
    return t


def funzioni(t):
    """Nome e corpo di funzioni e lambda con nome."""
    fine = coppie(t)
    for m in re.finditer(r'(?:auto|const auto)\s+(\w+)\s*=\s*\[[^\[\]]*\]\s*(?:\([^{}]*?\))?\s*(?:mutable)?\s*(?:->\s*[\w:<>]+)?\s*\{', t):
        a = m.end() - 1
        if a in fine: yield m.group(1), t[a:fine[a]]
    for m in re.finditer(r'(\w+)\s*\(', t):
        a = m.end() - 1
        if m.group(1) in NON_CHIAMATE or a not in fine: continue
        r = re.match(r'\s*(?:const)?\s*(?:noexcept)?\s*(?:->\s*[\w:<>]+)?\s*\{', t[fine[a] + 1:fine[a] + 80])
        if r:
            b = fine[a] + r.end()
            if b in fine: yield m.group(1), t[b:fine[b]]


def argomenti(t):
    v, p, inizio = [], 0, 0
    for i, c in enumerate(t):
        if c in '([{': p += 1
        elif c in ')]}': p -= 1
        elif c == ',' and p == 0: v.append(t[inizio:i]); inizio = i + 1
    return v + [t[inizio:]]


def main():
    file = sorted(f for d in ('nucleo', 'app', 'grafica') for f in (RADICE / d).rglob('*') if f.suffix in ('.cpp', '.hpp'))
    testi = {f: spoglia(f.read_text(encoding='utf-8')) for f in file}
    corpi = [c for t in testi.values() for c in funzioni(t)]
    nomi = set(DIRETTE)
    while True:                                             # chi chiama chi pesca, pesca
        nuovi = {n for n, c in corpi if n not in nomi | INNOCUE and pesca(c, nomi)}
        if not nuovi: break
        nomi |= nuovi
    trovati = 0
    for f, t in testi.items():
        fine = coppie(t)
        for m in re.finditer(r'([\w>])\s*\(', t):
            a = m.end() - 1
            parola = PAROLA.findall(t[max(0, a - 60):a])
            if a not in fine or (parola and parola[-1] in NON_CHIAMATE): continue
            chi = [x for x in (pesca(senza_lambda(x), nomi) for x in argomenti(t[a + 1:fine[a]])) if x]
            if len(chi) < 2: continue
            trovati += 1
            print(f"{f.relative_to(RADICE)}:{t.count(chr(10), 0, a) + 1}: {'  '.join('/'.join(sorted(set(x))) for x in chi)}\n    {' '.join(f.read_text(encoding='utf-8')[m.start() - 24:fine[a] + 1].split())[:230]}")
    print(f'{trovati} punti in cui l\'ordine dipende dal compilatore')
    return trovati > 0


if __name__ == '__main__':
    sys.exit(main())
