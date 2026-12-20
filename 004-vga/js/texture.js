(function (root) {
  "use strict";

  var VGA = root.VGA;

  function validaIdx(bytes) {
    var i, v;
    if (!bytes || bytes.length !== VGA.PAGINE * VGA.PAGINA) {
      return {
        ok: false,
        errore:
          "pareti.idx: attesi " +
          VGA.PAGINE * VGA.PAGINA +
          " byte, ricevuti " +
          (bytes ? bytes.length : 0) +
          ". Texture precedenti conservate.",
      };
    }
    for (i = 0; i < bytes.length; i++) {
      v = bytes[i];
      if ((v & 255) !== v) {
        return {
          ok: false,
          errore:
            "pareti.idx: valore fuori intervallo 0..255 al byte " +
            i +
            ". Texture precedenti conservate.",
        };
      }
    }
    return { ok: true };
  }

  function applicaIdx(stato, bytes) {
    var esito = validaIdx(bytes);
    if (!esito.ok) return { stato: stato, errore: esito.errore, cambiato: false };
    var copia = new Uint8Array(bytes.length);
    copia.set(bytes);
    return {
      stato: { muri: copia, origine: "locale" },
      errore: null,
      cambiato: true,
    };
  }

  function impostaPagina(paginaAttuale, n) {
    if (!Number.isInteger(n) || n < 0 || n > VGA.PAGINE - 1) {
      return {
        pagina: paginaAttuale,
        errore: "Pagina fuori intervallo 0..105. Pagina precedente conservata.",
        cambiato: false,
      };
    }
    return { pagina: n, errore: null, cambiato: true };
  }

  function metti(muri, pagina, x, y, indice) {
    muri[pagina * VGA.PAGINA + x * VGA.TEX + y] = indice;
  }

  function paginaMattoni(muri, pagina) {
    var x, y, riga, mx, my, tono;
    for (x = 0; x < 64; x++) {
      for (y = 0; y < 64; y++) {
        riga = Math.floor(y / 8);
        mx = (x + (riga & 1) * 8) % 16;
        my = y % 8;
        if (mx === 0 || my === 0) metti(muri, pagina, x, y, 6);
        else {
          tono = 52 + ((x * 3 + y * 5) % 4);
          metti(muri, pagina, x, y, tono);
        }
      }
    }
  }

  function paginaNicchia(muri, pagina) {
    var x, y, d;
    for (x = 0; x < 64; x++) {
      for (y = 0; y < 64; y++) {
        d = ((Math.floor(x / 8) + Math.floor(y / 8)) & 1) === 0;
        metti(muri, pagina, x, y, d ? 68 : 71);
        if (x % 8 === 0 || y % 8 === 0) metti(muri, pagina, x, y, 64);
      }
    }
  }

  function paginaPorta(muri, pagina) {
    var x, y, asse, traversa;
    for (x = 0; x < 64; x++) {
      for (y = 0; y < 64; y++) {
        asse = x < 4 || x > 59 || x > 30 && x < 34;
        traversa = y < 4 || y > 59 || (y > 28 && y < 34);
        if (asse || traversa) metti(muri, pagina, x, y, 86);
        else metti(muri, pagina, x, y, 82 + (x % 3));
        if (x > 40 && x < 48 && y > 30 && y < 40) metti(muri, pagina, x, y, 90);
      }
    }
  }

  /** Parete di controllo: campo piano con mirino di calibrazione. */
  function paginaControllo(muri, pagina) {
    var x, y, bordo, croce, angolo;
    for (x = 0; x < 64; x++) {
      for (y = 0; y < 64; y++) {
        bordo = x < 2 || y < 2 || x > 61 || y > 61;
        croce = Math.abs(x - 32) <= 1 || Math.abs(y - 32) <= 1;
        angolo =
          (x < 10 && y < 10 && (x === 9 || y === 9)) ||
          (x > 53 && y < 10 && (x === 54 || y === 9)) ||
          (x < 10 && y > 53 && (x === 9 || y === 54)) ||
          (x > 53 && y > 53 && (x === 54 || y === 54));
        if (bordo) metti(muri, pagina, x, y, 102);
        else if (croce || angolo) metti(muri, pagina, x, y, 108);
        else metti(muri, pagina, x, y, 100);
      }
    }
  }

  function paginaPilastro(muri, pagina) {
    var x, y, flauto;
    for (x = 0; x < 64; x++) {
      for (y = 0; y < 64; y++) {
        flauto = x % 8 < 2;
        metti(muri, pagina, x, y, flauto ? 114 : 118);
      }
    }
  }

  function paginaSegreto(muri, pagina) {
    var x, y;
    for (x = 0; x < 64; x++) {
      for (y = 0; y < 64; y++) {
        if (((x + y) & 7) === 0) metti(muri, pagina, x, y, 166);
        else metti(muri, pagina, x, y, 162);
      }
    }
  }

  function paginaVariante(muri, pagina) {
    var x, y, base, modo, tono;
    modo = pagina % 5;
    base = [48, 64, 160, 176, 208][modo];
    for (x = 0; x < 64; x++) {
      for (y = 0; y < 64; y++) {
        if (modo === 0) tono = base + ((x >> 3) & 7);
        else if (modo === 1) tono = base + ((y >> 3) & 7);
        else if (modo === 2) tono = base + (((x ^ y) >> 3) & 7);
        else if (modo === 3) tono = base + ((x + y + pagina) & 7);
        else tono = base + (((x * 3 + y + pagina) >> 2) & 7);
        metti(muri, pagina, x, y, tono);
      }
    }
  }

  function textureSintetiche() {
    var muri = new Uint8Array(VGA.PAGINE * VGA.PAGINA);
    var p;
    paginaMattoni(muri, 0);
    paginaNicchia(muri, 1);
    paginaPorta(muri, 2);
    paginaControllo(muri, 3);
    paginaPilastro(muri, 4);
    paginaSegreto(muri, 5);
    for (p = 6; p < VGA.PAGINE; p++) paginaVariante(muri, p);
    return muri;
  }

  function spriteVuoto(w, h) {
    return {
      w: w,
      h: h,
      indice: new Uint8Array(w * h),
      maschera: new Uint8Array(w * h),
    };
  }

  function plot(spr, x, y, colore) {
    if (x < 0 || y < 0 || x >= spr.w || y >= spr.h) return;
    var i = y * spr.w + x;
    spr.indice[i] = colore;
    spr.maschera[i] = 1;
  }

  /** Chiave originale di laboratorio, non uno sprite commerciale. */
  function spriteChiave() {
    var s = spriteVuoto(14, 22);
    var y, x;
    for (y = 2; y < 10; y++) {
      for (x = 2; x < 10; x++) {
        var anello = x === 2 || x === 9 || y === 2 || y === 9;
        var buco = x > 4 && x < 8 && y > 4 && y < 8;
        if (anello && !buco) plot(s, x, y, 136);
        else if (!buco && x > 2 && x < 9 && y > 2 && y < 9) plot(s, x, y, 132);
      }
    }
    for (y = 9; y < 20; y++) {
      plot(s, 6, y, 134);
      plot(s, 7, y, 136);
    }
    plot(s, 8, 12, 138);
    plot(s, 9, 12, 138);
    plot(s, 8, 16, 138);
    plot(s, 9, 16, 138);
    plot(s, 8, 19, 138);
    plot(s, 9, 19, 138);
    return s;
  }

  /** Targa di segnaletica, protetta dalla rimappatura. */
  function spriteSegnale() {
    var s = spriteVuoto(36, 16);
    var x, y;
    for (y = 0; y < 16; y++) {
      for (x = 0; x < 36; x++) {
        var bordo = x === 0 || y === 0 || x === 35 || y === 15 || x === 1 || y === 1 || x === 34 || y === 14;
        if (bordo) plot(s, x, y, 145);
        else plot(s, x, y, 149);
      }
    }
    for (x = 6; x < 22; x++) {
      plot(s, x, 7, 146);
      plot(s, x, 8, 146);
    }
    plot(s, 20, 5, 146);
    plot(s, 21, 5, 146);
    plot(s, 21, 6, 146);
    plot(s, 22, 6, 146);
    plot(s, 22, 7, 146);
    plot(s, 23, 7, 146);
    plot(s, 23, 8, 146);
    plot(s, 22, 8, 146);
    plot(s, 22, 9, 146);
    plot(s, 21, 9, 146);
    plot(s, 21, 10, 146);
    plot(s, 20, 10, 146);
    for (y = 4; y < 12; y++) plot(s, 28, y, 147);
    for (x = 26; x < 31; x++) plot(s, x, 4, 147);
    return s;
  }

  function leggi(muri, pagina, x, y) {
    return muri[VGA.indirizzo(pagina, x, y)];
  }

  VGA.texture = {
    validaIdx: validaIdx,
    applicaIdx: applicaIdx,
    impostaPagina: impostaPagina,
    sintetiche: textureSintetiche,
    spriteChiave: spriteChiave,
    spriteSegnale: spriteSegnale,
    leggi: leggi,
  };
})(typeof globalThis !== "undefined" ? globalThis : this);
