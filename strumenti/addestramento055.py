#!/usr/bin/env python3
"""La mappa della prima notte (nota 055): sette stanze in fila, una lezione alla volta. Scrive data/mappe/addestramento.map.
Le stanze si descrivono qui; ogni muro prende la pelle della stanza che gli sta davanti."""
import pathlib

W, H = 35, 18
# nome: x, y, w, h, muro sotto, muro sopra, pavimento, soffitto, altezza, volta
SALE = {
    'cantina': (1, 1, 6, 6, 'pietra', 'pietra_alta', 'selciato', 'pietra', 1.25, 'x'),
    'poligono': (8, 1, 9, 6, 'mattone_rosso', 'mattone_rosso', 'pavimento', 'soffitto', 1.6, ''),
    'infermeria': (18, 1, 6, 6, 'intonaco', 'intonaco', 'pavimento', 'soffitto', 1.45, ''),
    'guardiola': (25, 1, 9, 6, 'blu', 'blu_alta', 'selciato', 'soffitto', 1.35, ''),
    'deposito': (26, 9, 8, 8, 'acciaio', 'acciaio', 'pav_lamiera', 'lamiera', 1.7, ''),
    'radio': (19, 9, 6, 8, 'legno', 'legno', 'legno', 'grigio', 1.45, ''),
    'armeria': (13, 9, 5, 8, 'mattone_misto', 'mattone_rosso', 'pavimento', 'grigio', 1.5, ''),
    'corpo_di_guardia': (5, 9, 7, 8, 'pietra', 'pietra_alta', 'pavimento', 'pietra', 1.9, 'y'),
    'montacarichi': (2, 12, 2, 1, 'rivetti', 'rivetti', 'pav_lamiera', 'lamiera', 1.5, ''),
}
PORTE = [(7, 4, 'x', 'cantina'), (17, 3, 'x', 'poligono'), (24, 4, 'x', 'infermeria'), (29, 7, 'y', 'guardiola'), (25, 12, 'x', 'radio'), (18, 11, 'x', 'armeria'), (12, 13, 'x', 'armeria')]
COLONNE = [(7, 11), (9, 11), (7, 14), (9, 14)]
di = {}
for n, s in SALE.items():
    for y in range(s[1], s[1] + s[3]):
        for x in range(s[0], s[0] + s[2]):
            di[x, y] = n
di[29, 8] = 'deposito'                                      # il passaggio dietro la porta della guardiola


def aperta(n, piana=False):
    x, y, w, h, lato, alto, pav, sof, c, volta = SALE[n]
    return f'f=0 c={c} pav={pav} sof={sof} lato={lato} alto={alto}' + (f' volta={volta} rialzo=0.4' if volta and not piana else '')


def cella(x, y):
    for px, py, verso, n in PORTE:
        if (x, y) == (px, py):
            _, _, _, _, lato, alto, _, sof, _, _ = SALE[n]
            return f'f=0 c=1 pav=pav_lamiera sof={sof} lato=porta alto={alto} porta={verso}'
    if (x, y) == (4, 12):
        return 'f=0 c=0 pav=pav_lamiera sof=lamiera lato=saracinesca alto=pietra uso=saracinesca'
    if (x, y) == (29, 8):
        return 'f=0 c=1 pav=pav_lamiera sof=lamiera lato=acciaio alto=acciaio'
    if (x, y) in COLONNE:
        return aperta('corpo_di_guardia') + ' tondo'
    if (x, y) in di:
        return aperta(di[x, y])
    if (x, y) == (1, 12):
        return 'muro lato=uscita alto=rivetti uso=uscita'
    if (x, y) == (8, 8):
        return 'muro lato=leva alto=pietra_alta uso=leva'
    s = 'muro lato=pietra alto=pietra_alta'
    for f, dx, dy in (('o', -1, 0), ('e', 1, 0), ('n', 0, -1), ('s', 0, 1)):
        if (x + dx, y + dy) in di:
            q = SALE[di[x + dx, y + dy]]
            s += f' pelle_{f}={q[4]},{q[5]}'
    return s


LUCI = [  # x y z  r g b  raggio gruppo   (e la lampada che la fa)
    (4, 4, 1.0, 2.3, 1.8, 1.1, 6.5, 'tremula', None), (10.5, 3.5, 1.25, 2.3, 1.9, 1.2, 7, 'elettrica', 'lume'), (14.5, 3.5, 1.25, 2.3, 1.9, 1.2, 7, 'elettrica', 'lume'),
    (21, 3.5, 1.1, 1.8, 2.0, 1.9, 6.5, 'elettrica', 'lume'), (26.2, 5.8, 0.95, 1.9, 1.2, 0.6, 3.2, 'tremula', None), (32.6, 1.8, 0.95, 1.5, 0.9, 0.45, 3.6, 'tremula', None),
    (28.5, 12, 1.35, 1.7, 2.0, 1.9, 7, 'elettrica', 'lume'), (31.5, 14.8, 1.35, 1.7, 2.0, 1.9, 6, 'elettrica', 'lume'), (21.8, 12.5, 1.1, 2.3, 1.8, 1.1, 7.5, 'elettrica', 'lume'),
    (15.5, 12.8, 1.15, 2.2, 1.7, 1.0, 7, 'elettrica', 'lume'), (8.5, 12.8, 1.7, 2.3, 1.8, 1.1, 8.5, 'tremula', None), (8.5, 8.9, 1.1, 1.2, 0.9, 0.5, 3, 'fissa', None),
    (2.9, 12.5, 1.2, 1.5, 0.5, 0.3, 3, 'emergenza', None),
]
OGGETTI = '''
cantina: botte 1.5 1.5, botte 2.3 1.5, giara 6.4 1.6, botte 1.5 6.4, spighe 6.4 6.4, piantana 4 1.4, pasto 2.2 6.3
poligono: giara 15.5 1.6, vaso 14.3 1.5, giara 13 1.5, vaso 16.4 5.6, giara 15.2 6.3, vaso 13.6 6.4, vaso 16.4 1.6, tavolo 9.6 5.9, caricatore 9.6 5.8 0.47, caricatore 8.6 1.6, caricatore 8.7 6.4, armatura 11.5 1.4 0 90, lance 8.5 5.2
infermeria: branda 23.3 1.6 0 90, branda 23.3 6.3 0 90, lavabo 18.5 6.4, cura 20 5.6, cura 21.2 6.3, cassa2 21 1.7 0 90, vaso 18.5 1.5, granata 22.4 5
guardiola: piantana 26.2 6.3, piantana 33.3 1.5, tavola 31.6 6.2, ciotola 28 1.6, branda 33.3 4 0 90, gabbia 28.4 1.5 0.14, caricatore 33.2 6.3
deposito: barile 31.5 14.5, barile 32.3 13.4, barile 30.6 15.4, fusto 26.5 9.5, fusto 27.2 9.5, fusto 33.4 9.6, botte 33.4 16.4, botte 26.5 16.3, giara 33.4 11.2, caricatore 26.6 11, caricatore 28 16.3, cura 33.3 12.2
radio: radio 21.9 9.6 0 90, tavolo 23.6 15.6, vaso 24.4 9.5, alberello 19.6 16.3, stendardo 19.5 9.5, calice 23.6 15.5 0.47, spighe 24.4 16.4
armeria: doppietta 15.4 14.2 0 60, pallettoni 14 15.6, pallettoni 16.4 15.8, lance 13.5 9.6, lance 17.4 9.6, armatura 13.6 16.4 0 270, cura 17.3 13.5, caricatore 17.2 16.4
corpo_di_guardia: tavola 10.8 9.7, branda 5.6 16.3 0 90, branda 11.3 16.3 0 90, lance 5.5 9.6, stendardo 10 9.4, botte 5.6 14.8, caricatore 11.3 15.2, cura 6.8 16.4, caricatore 5.6 10.8, piantana 11.4 11, piantana 5.5 13.6
'''
NEMICI = [  # tipo x y gradi, ronda, dorme
    ('guardia', 31.0, 3.4, 0, '', True), ('guardia', 31.0, 13.2, 90, '', False), ('guardia', 30.0, 14.4, 0, '', False),
    ('guardia', 6.6, 12.6, 0, '6.6 12.6 0 6.6 15.4 0', False), ('guardia', 10.4, 10.6, 180, '10.4 10.6 0 6.2 10.4 0', False), ('ss', 8.5, 15.6, 270, '', False),
]
r = ['; La prima notte, il piano d\'addestramento della nota 055. Scritta da strumenti/addestramento055.py: si cambia lì.', 'titolo La prima notte', 'palette castello', f'presidio {len(NEMICI)}']
SEGNI = '#.abcdefghijklmnopqrstuvwxyzABCDEFGHIJKLMNOPQRSTUVWXYZ0123456789+-*%&@$!?~^=:<>()[]{}|/'
sigle, pianta = {}, []
for y in range(H):
    riga = ''
    for x in range(W):
        d = cella(x, y)
        if d not in sigle:
            sigle[d] = SEGNI[len(sigle)]
        riga += sigle[d]
    pianta.append(riga)
r += [f'cella {s} {d}' for d, s in sigle.items()]
r += ['partenza 2.2 4.2 0', 'quieta', 'ambiente 0.075 0.075 0.095']
r += [f'sala {n} {s[0]} {s[1]} {s[2]} {s[3]}' for n, s in SALE.items()]
r += ['luce ' + ' '.join(map(str, l[:8])) for l in LUCI]
for x, y, z, *_, che in LUCI:
    if che:
        c = SALE[di[int(x), int(y)]][8]
        r.append(f'oggetto {che} {x} {y} {round(c - 1.21, 2)}')
for riga in OGGETTI.strip().splitlines():
    for o in riga.split(': ', 1)[1].split(', '):
        p = o.split()
        r.append('oggetto ' + ' '.join(p + ['0'] * (4 - len(p))))
for t, x, y, a, ronda, dorme in NEMICI:
    r.append(f'nemico {t} {x} {y} 0 {a} {ronda}'.rstrip())
    r.append('addosso ' + ('munizioni' if t == 'ss' else 'niente'))
    if dorme:
        r.append('dorme')
r += ['vista poligono 8.8 5.4 0 338 0', 'vista cantina 2.0 5.6 0 318 0', 'vista infermeria 18.6 5.2 0 322 0', 'vista guardiola 25.6 4.4 0 350 0', 'vista deposito 28.8 9.6 0 62 0', 'vista radio 23.8 13.6 0 236 0', 'vista armeria 16.8 10.4 0 112 0', 'vista guardia 11.2 13.4 0 190 0']
r += ['pianta'] + pianta + ['fine']
f = pathlib.Path(__file__).resolve().parent.parent / 'data/mappe/addestramento.map'
f.write_text('\n'.join(r) + '\n', encoding='utf-8')
print(f, len(sigle), 'celle diverse')
