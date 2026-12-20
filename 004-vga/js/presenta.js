(function (root) {
  "use strict";

  var VGA = root.VGA;

  function creaImmagine(scala) {
    return new Uint8ClampedArray(VGA.W * scala * VGA.H * scala * 4);
  }

  function creaMaschera(scala) {
    return new Uint8Array(VGA.W * scala * VGA.H * scala);
  }

  /** Ingrandimento nearest-neighbor, senza mescolanza di colori. */
  function ingrandisci(indice, rgb, scala, dest) {
    var W = VGA.W * scala;
    var y, x, sy, sx, c, r, g, b, riga, o, i;
    for (y = 0; y < VGA.H; y++) {
      for (sy = 0; sy < scala; sy++) {
        riga = (y * scala + sy) * W;
        for (x = 0; x < VGA.W; x++) {
          i = indice[y * VGA.W + x];
          r = rgb[i * 3];
          g = rgb[i * 3 + 1];
          b = rgb[i * 3 + 2];
          for (sx = 0; sx < scala; sx++) {
            o = (riga + x * scala + sx) * 4;
            dest[o] = r;
            dest[o + 1] = g;
            dest[o + 2] = b;
            dest[o + 3] = 255;
          }
        }
      }
    }
    return dest;
  }

  function ingrandisciMaschera(src, scala, dest) {
    var W = VGA.W * scala;
    var y, x, sy, sx, v, riga;
    for (y = 0; y < VGA.H; y++) {
      for (sy = 0; sy < scala; sy++) {
        riga = (y * scala + sy) * W;
        for (x = 0; x < VGA.W; x++) {
          v = src[y * VGA.W + x];
          for (sx = 0; sx < scala; sx++) dest[riga + x * scala + sx] = v;
        }
      }
    }
    return dest;
  }

  function sulCanvas(canvas, immagine, scala) {
    var w = VGA.W * scala;
    var h = VGA.H * scala;
    if (canvas.width !== w) canvas.width = w;
    if (canvas.height !== h) canvas.height = h;
    var ctx = canvas.getContext("2d", { alpha: false, willReadFrequently: true });
    ctx.imageSmoothingEnabled = false;
    var dati = new ImageData(immagine, w, h);
    ctx.putImageData(dati, 0, 0);
    return ctx;
  }

  function fuoriPalette(immagine, rgb) {
    var set = new Set();
    var i, k, n;
    for (i = 0; i < 256; i++) {
      set.add((rgb[i * 3] << 16) | (rgb[i * 3 + 1] << 8) | rgb[i * 3 + 2]);
    }
    n = 0;
    for (i = 0; i < immagine.length; i += 4) {
      k = (immagine[i] << 16) | (immagine[i + 1] << 8) | immagine[i + 2];
      if (!set.has(k)) n++;
    }
    return n;
  }

  function contaSe(imgA, imgB, maschera, valore) {
    var n = 0;
    var pixel = imgA.length >> 2;
    var i, o;
    for (i = 0; i < pixel; i++) {
      if (maschera && maschera[i] !== valore) continue;
      o = i << 2;
      if (imgA[o] !== imgB[o] || imgA[o + 1] !== imgB[o + 1] || imgA[o + 2] !== imgB[o + 2]) n++;
    }
    return n;
  }

  function contaDiversi(imgA, imgB) {
    return contaSe(imgA, imgB, null, 0);
  }

  VGA.presenta = {
    creaImmagine: creaImmagine,
    creaMaschera: creaMaschera,
    ingrandisci: ingrandisci,
    ingrandisciMaschera: ingrandisciMaschera,
    sulCanvas: sulCanvas,
    fuoriPalette: fuoriPalette,
    contaSe: contaSe,
    contaDiversi: contaDiversi,
  };
})(typeof globalThis !== "undefined" ? globalThis : this);
