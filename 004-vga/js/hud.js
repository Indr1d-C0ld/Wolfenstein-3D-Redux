(function (root) {
  "use strict";

  var VGA = root.VGA;

  var FONT = {
    " ": [0, 0, 0, 0, 0, 0, 0],
    A: [14, 17, 17, 31, 17, 17, 17],
    C: [14, 17, 16, 16, 16, 17, 14],
    E: [31, 16, 16, 30, 16, 16, 31],
    G: [14, 17, 16, 23, 17, 17, 14],
    H: [17, 17, 17, 31, 17, 17, 17],
    I: [31, 4, 4, 4, 4, 4, 31],
    L: [16, 16, 16, 16, 16, 16, 31],
    N: [17, 25, 21, 19, 17, 17, 17],
    O: [14, 17, 17, 17, 17, 17, 14],
    P: [30, 17, 17, 30, 16, 16, 16],
    R: [30, 17, 17, 30, 20, 18, 17],
    S: [15, 16, 16, 14, 1, 1, 30],
    T: [31, 4, 4, 4, 4, 4, 4],
    V: [17, 17, 17, 17, 17, 10, 4],
    0: [14, 17, 19, 21, 25, 17, 14],
    1: [4, 12, 4, 4, 4, 4, 14],
    2: [14, 17, 1, 2, 4, 8, 31],
    3: [30, 1, 1, 14, 1, 1, 30],
    4: [18, 18, 18, 31, 2, 2, 2],
    5: [31, 16, 16, 30, 1, 1, 30],
    6: [14, 16, 16, 30, 17, 17, 14],
    7: [31, 1, 2, 4, 8, 8, 8],
    8: [14, 17, 17, 14, 17, 17, 14],
    9: [14, 17, 17, 15, 1, 1, 14],
  };

  function testo(buf, x, y, str, colore) {
    var s, ch, g, row, col, px, py, i;
    for (s = 0; s < str.length; s++) {
      ch = str.charAt(s);
      g = FONT[ch] || FONT[" "];
      for (row = 0; row < 7; row++) {
        for (col = 0; col < 5; col++) {
          if ((g[row] & (1 << (4 - col))) === 0) continue;
          px = x + col;
          py = y + row;
          if (px < 0 || py < VGA.VIEW_H || px >= VGA.W || py >= VGA.H) continue;
          i = py * VGA.W + px;
          buf.indice[i] = colore;
          buf.tag[i] = VGA.TAG_HUD;
          buf.luce[i] = 0;
        }
      }
      x += 6;
    }
    return x;
  }

  function rett(buf, x, y, w, h, colore) {
    var yy, xx, i;
    for (yy = 0; yy < h; yy++) {
      for (xx = 0; xx < w; xx++) {
        i = (y + yy) * VGA.W + (x + xx);
        buf.indice[i] = colore;
        buf.tag[i] = VGA.TAG_HUD;
        buf.luce[i] = 0;
      }
    }
  }

  function disegna(buf) {
    var y, x, i;
    for (y = VGA.VIEW_H; y < VGA.H; y++) {
      for (x = 0; x < VGA.W; x++) {
        i = y * VGA.W + x;
        buf.indice[i] = 2;
        buf.tag[i] = VGA.TAG_HUD;
        buf.luce[i] = 0;
      }
    }
    rett(buf, 0, VGA.VIEW_H, VGA.W, 2, 12);
    testo(buf, 8, 166, "LAB 004", 15);
    testo(buf, 80, 166, "VGA", 14);
    testo(buf, 8, 178, "VITA", 22);
    rett(buf, 40, 179, 52, 5, 4);
    rett(buf, 40, 179, 40, 5, 20);
    testo(buf, 98, 178, "100", 15);
    testo(buf, 140, 178, "COLPI", 15);
    testo(buf, 188, 178, "08", 146);
    testo(buf, 220, 178, "CHIAVE", 136);
    rett(buf, 268, 176, 9, 11, 134);
    rett(buf, 271, 179, 3, 3, 2);
    testo(buf, 8, 190, "PIANO", 12);
    rett(buf, 48, 190, 8, 7, 100);
    rett(buf, 58, 190, 8, 7, 52);
    rett(buf, 68, 190, 8, 7, 68);
  }

  VGA.hud = { disegna: disegna, FONT: FONT };
})(typeof globalThis !== "undefined" ? globalThis : this);
