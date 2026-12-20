(function (root) {
  "use strict";

  var VGA = root.VGA;

  /**
   * Ordine, per texel di muro non protetto. Pavimento e soffitto ricevono
   * solo i passi 1 e 4 (non hanno un punto di superficie per la lampada).
   *
   * 1. Distanza — scurisce con la distanza perpendicolare alla camera.
   * 2. Luce locale — schiarisce se il punto è nel raggio della lampada.
   * 3. Ombra da occlusione — dipende dalla posizione della lampada.
   *    Se la luce locale è accesa, l'ombra ne toglie il contributo.
   *    In ogni caso, se l'interruttore ombra è acceso, applica uno scurimento.
   *    Con l'ombra spenta il raggio di occlusione non viene usato.
   * 4. Lampo — impulso globale funzione del tempo di scena (fisso nei test).
   *
   * Intensità 128 = identità della tabella di rimappatura.
   * HUD, chiave e segnaletica non passano da questa funzione.
   */
  var ORDINE = [
    {
      id: "distanza",
      titolo: "Distanza",
      testo: "Scurisce muri, pavimento e soffitto in base alla distanza. Non tocca HUD, chiave e segnaletica.",
    },
    {
      id: "luce",
      titolo: "Luce locale",
      testo: "Schiarisce solo i muri nel raggio della lampada. Indipendente dall'ombra: se l'ombra è spenta illumina anche dietro il pilastro.",
    },
    {
      id: "occlusione",
      titolo: "Ombra da occlusione",
      testo: "Se il segmento lampada–superficie incontra un solido, scurisce. Con la luce accesa ne annulla prima il contributo. Non agisce su pavimento e soffitto.",
    },
    {
      id: "lampo",
      titolo: "Lampo",
      testo: "Aggiunge un impulso legato al tempo di scena, uguale per tutta la vista. A tempo 0 l'impulso è nullo.",
    },
  ];

  function lampo(tempo) {
    var fase = tempo * ((Math.PI * 2) / 2.2);
    var s = Math.sin(fase);
    if (s <= 0) return 0;
    return Math.round(s * s * 64);
  }

  function intensita(p) {
    var inten = VGA.NEUTRO;
    var aggiunta = 0;
    var e = p.effetti;
    var t;
    if (e.distanza) {
      t = VGA.clamp((p.dist - 1) / 16, 0, 1);
      inten = Math.round(VGA.NEUTRO * (1 - 0.7 * t));
    }
    if (e.luce && p.contrib > 0) {
      aggiunta = Math.round(p.contrib * 78);
      inten += aggiunta;
    }
    if (e.occlusione && p.occluso) {
      inten -= aggiunta;
      inten -= 36;
    }
    if (e.lampo) inten += p.lampo;
    if (inten < 0) return 0;
    if (inten > 255) return 255;
    return inten;
  }

  function intensitaOrizzonte(effetti, y, flash) {
    var inten = VGA.NEUTRO;
    var dy, far;
    if (effetti.distanza) {
      dy = Math.abs(y - 79.5);
      far = 1 - VGA.clamp(dy / 80, 0, 1);
      inten = Math.round(VGA.NEUTRO * (1 - 0.62 * far));
    }
    if (effetti.lampo) inten += flash;
    if (inten < 0) return 0;
    if (inten > 255) return 255;
    return inten;
  }

  function contributo(hx, hy, luci, raggio) {
    var best = 0;
    var i, L, dx, dy, d, a, c;
    for (i = 0; i < luci.length; i++) {
      L = luci[i];
      dx = hx - (L.x + 0.5);
      dy = hy - (L.y + 0.5);
      d = Math.hypot(dx, dy);
      if (d >= raggio) continue;
      a = 1 - d / raggio;
      c = a * a;
      if (c > best) best = c;
    }
    return best;
  }

  /**
   * true se fra la lampada e il punto (interno alla cella colpita)
   * si entra in una cella solida diversa dalla destinazione.
   */
  function segmentoOccluso(x0, y0, x1, y1, solido) {
    var cx = Math.floor(x0);
    var cy = Math.floor(y0);
    var tx = Math.floor(x1);
    var ty = Math.floor(y1);
    var dx = x1 - x0;
    var dy = y1 - y0;
    var stepX = dx < 0 ? -1 : 1;
    var stepY = dy < 0 ? -1 : 1;
    var tDeltaX = dx === 0 ? Infinity : Math.abs(1 / dx);
    var tDeltaY = dy === 0 ? Infinity : Math.abs(1 / dy);
    var tMaxX, tMaxY, n;
    if (dx === 0) tMaxX = Infinity;
    else if (dx > 0) tMaxX = (cx + 1 - x0) * tDeltaX;
    else tMaxX = (x0 - cx) * tDeltaX;
    if (dy === 0) tMaxY = Infinity;
    else if (dy > 0) tMaxY = (cy + 1 - y0) * tDeltaY;
    else tMaxY = (y0 - cy) * tDeltaY;

    for (n = 0; n < 96; n++) {
      if (cx === tx && cy === ty) return false;
      if (tMaxX < tMaxY) {
        cx += stepX;
        if (cx === tx && cy === ty) return false;
        if (cx < 0 || cy < 0 || cx > 63 || cy > 63) return true;
        if (solido[cy * 64 + cx]) return true;
        tMaxX += tDeltaX;
      } else if (tMaxY < tMaxX) {
        cy += stepY;
        if (cx === tx && cy === ty) return false;
        if (cx < 0 || cy < 0 || cx > 63 || cy > 63) return true;
        if (solido[cy * 64 + cx]) return true;
        tMaxY += tDeltaY;
      } else {
        cx += stepX;
        cy += stepY;
        if (cx === tx && cy === ty) return false;
        if (cx < 0 || cy < 0 || cx > 63 || cy > 63) return true;
        if (solido[cy * 64 + cx]) return true;
        tMaxX += tDeltaX;
        tMaxY += tDeltaY;
      }
    }
    return false;
  }

  VGA.effetti = {
    ORDINE: ORDINE,
    lampo: lampo,
    intensita: intensita,
    intensitaOrizzonte: intensitaOrizzonte,
    contributo: contributo,
    segmentoOccluso: segmentoOccluso,
    spenti: function () {
      return { distanza: false, luce: false, occlusione: false, lampo: false };
    },
  };
})(typeof globalThis !== "undefined" ? globalThis : this);
