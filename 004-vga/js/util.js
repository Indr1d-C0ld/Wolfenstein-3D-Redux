(function (root) {
  "use strict";

  var VGA = root.VGA || (root.VGA = {});

  VGA.W = 320;
  VGA.H = 200;
  VGA.VIEW_H = 160;
  VGA.HUD_H = 40;
  VGA.SCALA = 2;
  VGA.PAGINE = 106;
  VGA.PAGINA = 4096;
  VGA.TEX = 64;
  VGA.NEUTRO = 128;
  VGA.TEMPO_ZERO = 0;
  VGA.TEMPO_LAMPO = 0.55;

  VGA.clamp = function (v, a, b) {
    return v < a ? a : v > b ? b : v;
  };

  /** Indice nel file pareti.idx: pagina * 4096 + x * 64 + y. */
  VGA.indirizzo = function (pagina, x, y) {
    return pagina * 4096 + x * 64 + y;
  };

  VGA.TAG_MONDO = 0;
  VGA.TAG_HUD = 1;
  VGA.TAG_CHIAVE = 2;
  VGA.TAG_SEGNALE = 3;
  VGA.TAG_CONTROLLO = 4;
})(typeof globalThis !== "undefined" ? globalThis : this);
