(function (root) {
  "use strict";

  var VGA = root.VGA;

  /** Canale VGA a 6 bit (0..63) → 8 bit, come ECWolf v_palette.cpp. */
  function espandiCanale(v) {
    return Math.floor(v * 255 / 63);
  }

  function scrivi(rgb, i, r, g, b) {
    rgb[i * 3] = r;
    rgb[i * 3 + 1] = g;
    rgb[i * 3 + 2] = b;
  }

  function rampa(rgb, inizio, n, c0, c1) {
    var i, t;
    for (i = 0; i < n; i++) {
      t = n === 1 ? 0 : i / (n - 1);
      scrivi(
        rgb,
        inizio + i,
        Math.round(c0[0] + (c1[0] - c0[0]) * t),
        Math.round(c0[1] + (c1[1] - c0[1]) * t),
        Math.round(c0[2] + (c1[2] - c0[2]) * t)
      );
    }
  }

  /**
   * Palette originale di laboratorio, 256 colori.
   * Le rampe lasciano margine sopra e sotto i toni usati dalle texture,
   * così la rimappatura schiarisce e scurisce restando nel colore.
   * Non è la palette del programma DOS né di WL6.
   */
  function paletteSintetica() {
    var rgb = new Uint8Array(768);
    var i;
    rampa(rgb, 0, 16, [0, 0, 0], [236, 236, 236]);
    rampa(rgb, 16, 16, [48, 8, 8], [252, 96, 84]);
    rampa(rgb, 32, 8, [8, 14, 28], [96, 140, 196]);
    rampa(rgb, 40, 8, [28, 16, 8], [168, 112, 64]);
    rampa(rgb, 48, 16, [32, 20, 12], [236, 176, 112]);
    rampa(rgb, 64, 16, [8, 32, 34], [120, 228, 206]);
    rampa(rgb, 80, 16, [48, 24, 8], [244, 176, 72]);
    rampa(rgb, 96, 16, [16, 22, 36], [168, 196, 228]);
    rampa(rgb, 112, 16, [28, 30, 34], [214, 218, 224]);
    rampa(rgb, 128, 16, [64, 40, 8], [255, 214, 72]);
    scrivi(rgb, 144, 8, 8, 8);
    scrivi(rgb, 145, 252, 252, 244);
    scrivi(rgb, 146, 252, 214, 40);
    scrivi(rgb, 147, 220, 48, 36);
    scrivi(rgb, 148, 36, 96, 196);
    scrivi(rgb, 149, 20, 20, 20);
    scrivi(rgb, 150, 244, 244, 236);
    scrivi(rgb, 151, 180, 140, 48);
    for (i = 152; i < 160; i++) scrivi(rgb, i, 20 + i, 16, 12);
    rampa(rgb, 160, 16, [12, 28, 14], [150, 210, 84]);
    rampa(rgb, 176, 16, [40, 16, 28], [220, 120, 150]);
    rampa(rgb, 192, 16, [24, 20, 8], [210, 160, 48]);
    rampa(rgb, 208, 16, [8, 28, 16], [80, 200, 110]);
    rampa(rgb, 224, 16, [24, 12, 32], [170, 110, 210]);
    rampa(rgb, 240, 16, [48, 48, 40], [255, 255, 250]);
    return rgb;
  }

  function piuVicino(rgb, r, g, b) {
    var best = 0;
    var bestD = 1e12;
    var i, dr, dg, db, d;
    for (i = 0; i < 256; i++) {
      dr = r - rgb[i * 3];
      dg = g - rgb[i * 3 + 1];
      db = b - rgb[i * 3 + 2];
      d = dr * dr + dg * dg + db * db;
      if (d < bestD) {
        bestD = d;
        best = i;
      }
    }
    return best;
  }

  /**
   * Tabella [intensità 0..255][indice] → indice della palette attiva.
   * A intensità neutra (128) la riga è l'identità, anche con colori duplicati.
   */
  function costruisciRimappa(rgb) {
    var lut = new Uint8Array(256 * 256);
    var inten, i, scala, r, g, b;
    for (inten = 0; inten < 256; inten++) {
      if (inten === VGA.NEUTRO) {
        for (i = 0; i < 256; i++) lut[(inten << 8) | i] = i;
        continue;
      }
      scala = inten / VGA.NEUTRO;
      for (i = 0; i < 256; i++) {
        r = rgb[i * 3] * scala;
        g = rgb[i * 3 + 1] * scala;
        b = rgb[i * 3 + 2] * scala;
        if (r < 0) r = 0;
        else if (r > 255) r = 255;
        if (g < 0) g = 0;
        else if (g > 255) g = 255;
        if (b < 0) b = 0;
        else if (b > 255) b = 255;
        lut[(inten << 8) | i] = piuVicino(rgb, r, g, b);
      }
    }
    return lut;
  }

  function validaDac(bytes) {
    var i;
    if (!bytes || bytes.length !== 768) {
      return {
        ok: false,
        errore:
          "gamepal.dac: attesi 768 byte, ricevuti " +
          (bytes ? bytes.length : 0) +
          ". Palette precedente conservata.",
      };
    }
    for (i = 0; i < 768; i++) {
      if ((bytes[i] & 255) !== bytes[i] || bytes[i] > 63) {
        return {
          ok: false,
          errore:
            "gamepal.dac: valore " +
            bytes[i] +
            " fuori intervallo 0..63 al byte " +
            i +
            ". Palette precedente conservata.",
        };
      }
    }
    return { ok: true };
  }

  function dacVersoRgb(bytes) {
    var rgb = new Uint8Array(768);
    var i, v;
    for (i = 0; i < 768; i++) {
      v = bytes[i];
      rgb[i] = espandiCanale(v);
    }
    return rgb;
  }

  function somma(rgb) {
    var s = 0;
    var i;
    for (i = 0; i < rgb.length; i++) s = (s + rgb[i]) >>> 0;
    return s;
  }

  /**
   * Applica un DAC solo se è valido. In caso di errore lo stato resta identico.
   */
  function applicaDac(stato, bytes) {
    var esito = validaDac(bytes);
    if (!esito.ok) return { stato: stato, errore: esito.errore, cambiato: false };
    return {
      stato: {
        rgb: dacVersoRgb(bytes),
        origine: "locale",
        nome: stato && stato.nome ? stato.nome : "gamepal.dac",
      },
      errore: null,
      cambiato: true,
    };
  }

  VGA.palette = {
    espandiCanale: espandiCanale,
    sintetica: paletteSintetica,
    costruisciRimappa: costruisciRimappa,
    validaDac: validaDac,
    dacVersoRgb: dacVersoRgb,
    somma: somma,
    applicaDac: applicaDac,
    piuVicino: piuVicino,
  };
})(typeof globalThis !== "undefined" ? globalThis : this);
