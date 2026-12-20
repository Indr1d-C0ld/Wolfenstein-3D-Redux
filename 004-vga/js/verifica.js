(function (root) {
  "use strict";

  var VGA = root.VGA;

  function mediana(campioni) {
    var s = campioni.slice().sort(function (a, b) {
      return a - b;
    });
    return s[Math.floor(s.length / 2)];
  }

  function p95(campioni) {
    var s = campioni.slice().sort(function (a, b) {
      return a - b;
    });
    var i = Math.min(s.length - 1, Math.ceil(s.length * 0.95) - 1);
    return s[i];
  }

  function ambiente() {
    var mappa = VGA.mappa.crea();
    var rgb = VGA.palette.sintetica();
    var lut = VGA.palette.costruisciRimappa(rgb);
    var muri = VGA.texture.sintetiche();
    var mondo = VGA.mappa.prepara(mappa);
    var pagine = { muro: 0, nicchia: 1, porta: 2, controllo: 3, pilastro: 4, segreto: 5 };
    var chiave = VGA.texture.spriteChiave();
    var segnale = VGA.texture.spriteSegnale();
    return {
      mappa: mappa,
      rgb: rgb,
      lut: lut,
      muri: muri,
      mondo: mondo,
      pagine: pagine,
      chiave: chiave,
      segnale: segnale,
      cam0: VGA.camera.daMappa(mappa),
    };
  }

  function opzioniRender(amb, buf, cam, effetti, tempo) {
    return {
      buf: buf,
      cam: cam,
      mondo: amb.mondo,
      effetti: effetti,
      tempo: tempo,
      lut: amb.lut,
      muri: amb.muri,
      pagine: amb.pagine,
      spriteChiave: amb.chiave,
      spriteSegnale: amb.segnale,
    };
  }

  function blocchiUniformi(indice, rgb, scala) {
    var img = VGA.presenta.creaImmagine(scala);
    VGA.presenta.ingrandisci(indice, rgb, scala, img);
    var W = VGA.W * scala;
    var y, x, sy, sx, o0, o, r, g, b;
    for (y = 0; y < VGA.H; y += 17) {
      for (x = 0; x < VGA.W; x += 19) {
        o0 = ((y * scala) * W + x * scala) * 4;
        r = img[o0];
        g = img[o0 + 1];
        b = img[o0 + 2];
        for (sy = 0; sy < scala; sy++) {
          for (sx = 0; sx < scala; sx++) {
            o = ((y * scala + sy) * W + (x * scala + sx)) * 4;
            if (img[o] !== r || img[o + 1] !== g || img[o + 2] !== b) return false;
          }
        }
      }
    }
    return true;
  }

  function esegui(opts) {
    opts = opts || {};
    var scala = opts.scala || VGA.SCALA;
    var prove = [];
    var ok = true;
    function check(nome, cond, extra) {
      var voce = { nome: nome, ok: !!cond };
      if (extra) {
        var k;
        for (k in extra) if (Object.prototype.hasOwnProperty.call(extra, k)) voce[k] = extra[k];
      }
      prove.push(voce);
      if (!cond) ok = false;
    }

    check("espandi 0", VGA.palette.espandiCanale(0) === 0);
    check("espandi 1", VGA.palette.espandiCanale(1) === 4);
    check("espandi 16", VGA.palette.espandiCanale(16) === 64);
    check("espandi 32", VGA.palette.espandiCanale(32) === 129);
    check("espandi 63", VGA.palette.espandiCanale(63) === 255);

    var dacOk = new Uint8Array(768);
    var i;
    for (i = 0; i < 768; i++) dacOk[i] = i % 64;
    check("DAC valido", VGA.palette.validaDac(dacOk).ok === true);
    var rgbDac = VGA.palette.dacVersoRgb(dacOk);
    check("DAC espande il primo canale", rgbDac[1] === VGA.palette.espandiCanale(1));
    var statoPal = { rgb: VGA.palette.sintetica(), origine: "sintetica" };
    var rifiuto = VGA.palette.applicaDac(statoPal, new Uint8Array(10));
    check("DAC corto conserva lo stato", rifiuto.cambiato === false && rifiuto.stato === statoPal);
    var sporco = new Uint8Array(768);
    sporco[3] = 64;
    var rifiuto2 = VGA.palette.applicaDac(statoPal, sporco);
    check("DAC fuori range conserva lo stato", rifiuto2.cambiato === false && rifiuto2.stato.origine === "sintetica");
    var accettato = VGA.palette.applicaDac(statoPal, dacOk);
    check("DAC valido sostituisce la palette", accettato.cambiato === true && accettato.stato.origine === "locale");

    var idxCorto = VGA.texture.applicaIdx({ muri: new Uint8Array(8), origine: "sintetica" }, new Uint8Array(4));
    check("IDX corto conserva le texture", idxCorto.cambiato === false);
    var pagina = VGA.texture.impostaPagina(3, 4.2);
    check("pagina non intera conservata", pagina.cambiato === false && pagina.pagina === 3);
    var pagina2 = VGA.texture.impostaPagina(3, 200);
    check("pagina fuori intervallo conservata", pagina2.cambiato === false && pagina2.pagina === 3);
    var pagina3 = VGA.texture.impostaPagina(3, 12);
    check("pagina valida", pagina3.cambiato === true && pagina3.pagina === 12);
    check(
      "indirizzo pagina x y",
      VGA.indirizzo(2, 3, 4) === 2 * 4096 + 3 * 64 + 4
    );

    var amb = opts.amb || ambiente();
    var validazione = VGA.mappa.valida(amb.mappa);
    check("mappa valida", validazione.ok === true, { errori: validazione.errori });
    var conn = VGA.mappa.connessa(amb.mappa);
    check("chiave raggiungibile", conn.chiave === true);
    check("obiettivo raggiungibile", conn.obiettivo === true);
    check("uscita raggiungibile", conn.uscita === true);
    check("entità raggiungibili", conn.entita === true);
    check("segreto raggiungibile", conn.segreto === true);
    if (opts.jsonTesto) {
      var daFile = JSON.parse(opts.jsonTesto);
      check("mappa.json coincide col generatore", VGA.mappa.uguale(daFile, amb.mappa));
    }

    var lut = amb.lut;
    var identita = true;
    for (i = 0; i < 256; i++) {
      if (lut[(VGA.NEUTRO << 8) | i] !== i) identita = false;
    }
    check("rimappa identità a intensità 128", identita);
    var campione = 52;
    var schiarito = lut[(200 << 8) | campione];
    check("la luce cambia un tono di muro", schiarito !== campione, {
      da: campione,
      a: schiarito,
    });

    var L = amb.mondo.luci[0];
    var lx = L.x + 0.5;
    var ly = L.y + 0.5;
    var solido = amb.mondo.solido;
    var nord = VGA.effetti.segmentoOccluso(lx, ly, 16.5, 8.001, solido);
    var sud = VGA.effetti.segmentoOccluso(lx, ly, 16.5, 9.999, solido);
    var ovest = VGA.effetti.segmentoOccluso(lx, ly, 16.001, 8.5, solido);
    check("faccia nord del pilastro illuminabile", nord === false);
    check("faccia sud del pilastro occlusa", sud === true);
    check("faccia ovest del pilastro illuminabile", ovest === false);
    check("lampo nullo a tempo 0", VGA.effetti.lampo(0) === 0);
    check("lampo positivo a tempo 0,55", VGA.effetti.lampo(VGA.TEMPO_LAMPO) > 0);

    var spenti = VGA.effetti.spenti();
    var soloLuce = { distanza: false, luce: true, occlusione: false, lampo: false };
    var tutti = { distanza: true, luce: true, occlusione: true, lampo: true };
    var bufA = VGA.raycast.creaBuffer();
    var bufB = VGA.raycast.creaBuffer();
    var bufA2 = VGA.raycast.creaBuffer();
    var cam = VGA.camera.copia(amb.cam0);
    var statsA = VGA.raycast.render(opzioniRender(amb, bufA, cam, spenti, VGA.TEMPO_ZERO));
    VGA.raycast.render(opzioniRender(amb, bufB, cam, soloLuce, VGA.TEMPO_ZERO));
    var statsA2 = VGA.raycast.render(opzioniRender(amb, bufA2, cam, spenti, VGA.TEMPO_ZERO));

    check("nicchia visibile dalla partenza", statsA.nicchia > 0, { pixel: statsA.nicchia });
    check("porta visibile dalla partenza", statsA.porta > 0, { pixel: statsA.porta });
    check("pilastro visibile dalla partenza", statsA.pilastro > 0, { pixel: statsA.pilastro });
    check("parete di controllo visibile", statsA.controllo > 0, { pixel: statsA.controllo });
    check("chiave visibile", statsA.chiave > 0, { pixel: statsA.chiave });
    check("segnaletica visibile", statsA.segnaletica > 0, { pixel: statsA.segnaletica });
    check("area illuminata non vuota", statsA.illuminati > 0, { pixel: statsA.illuminati });

    var imgA = VGA.presenta.creaImmagine(scala);
    var imgB = VGA.presenta.creaImmagine(scala);
    var imgA2 = VGA.presenta.creaImmagine(scala);
    VGA.presenta.ingrandisci(bufA.indice, amb.rgb, scala, imgA);
    VGA.presenta.ingrandisci(bufB.indice, amb.rgb, scala, imgB);
    VGA.presenta.ingrandisci(bufA2.indice, amb.rgb, scala, imgA2);

    var fuori = VGA.presenta.fuoriPalette(imgA, amb.rgb) + VGA.presenta.fuoriPalette(imgB, amb.rgb);
    check("pixel RGB fuori palette sul canvas finale", fuori === 0, { fuori: fuori });

    var diffAA = VGA.presenta.contaDiversi(imgA, imgA2);
    check("differenze A/A di ritorno", diffAA === 0, { differenze: diffAA });

    var maskLuce = VGA.presenta.creaMaschera(scala);
    var maskTag = VGA.presenta.creaMaschera(scala);
    VGA.presenta.ingrandisciMaschera(bufA.luce, scala, maskLuce);
    VGA.presenta.ingrandisciMaschera(bufA.tag, scala, maskTag);
    var diffLuce = VGA.presenta.contaSe(imgA, imgB, maskLuce, 1);
    check("differenze A/B nell'area illuminata", diffLuce > 0, { differenze: diffLuce });

    var diffHud = VGA.presenta.contaSe(imgA, imgB, maskTag, VGA.TAG_HUD);
    var diffCtrl = VGA.presenta.contaSe(imgA, imgB, maskTag, VGA.TAG_CONTROLLO);
    var diffChiave = VGA.presenta.contaSe(imgA, imgB, maskTag, VGA.TAG_CHIAVE);
    var diffSegnale = VGA.presenta.contaSe(imgA, imgB, maskTag, VGA.TAG_SEGNALE);
    check("HUD invariato con sola luce locale", diffHud === 0, { differenze: diffHud });
    check("campione di controllo invariato con sola luce locale", diffCtrl === 0, {
      differenze: diffCtrl,
    });
    check("chiave protetta", diffChiave === 0, { differenze: diffChiave });
    check("segnaletica protetta", diffSegnale === 0, { differenze: diffSegnale });

    var controlloIlluminato = 0;
    var p;
    for (p = 0; p < bufA.tag.length; p++) {
      if (bufA.tag[p] === VGA.TAG_CONTROLLO && bufA.luce[p]) controlloIlluminato++;
    }
    check("la parete di controllo è fuori dal raggio", controlloIlluminato === 0, {
      pixel: controlloIlluminato,
    });

    var bufFlash = VGA.raycast.creaBuffer();
    var bufTutti = VGA.raycast.creaBuffer();
    VGA.raycast.render(opzioniRender(amb, bufFlash, cam, { distanza: false, luce: false, occlusione: false, lampo: true }, VGA.TEMPO_LAMPO));
    VGA.raycast.render(opzioniRender(amb, bufTutti, cam, tutti, VGA.TEMPO_LAMPO));
    var imgF = VGA.presenta.creaImmagine(scala);
    var imgT = VGA.presenta.creaImmagine(scala);
    VGA.presenta.ingrandisci(bufFlash.indice, amb.rgb, scala, imgF);
    VGA.presenta.ingrandisci(bufTutti.indice, amb.rgb, scala, imgT);
    var maskF = VGA.presenta.creaMaschera(scala);
    VGA.presenta.ingrandisciMaschera(bufFlash.tag, scala, maskF);
    check(
      "il lampo non altera l'HUD",
      VGA.presenta.contaSe(imgA, imgF, maskF, VGA.TAG_HUD) === 0
    );
    check(
      "il lampo cambia il mondo",
      VGA.presenta.contaSe(imgA, imgF, maskF, VGA.TAG_MONDO) > 0
    );
    check(
      "tutti gli effetti non alterano HUD, chiave e segnaletica",
      VGA.presenta.contaSe(imgA, imgT, maskF, VGA.TAG_HUD) === 0 &&
        VGA.presenta.contaSe(imgA, imgT, maskF, VGA.TAG_CHIAVE) === 0 &&
        VGA.presenta.contaSe(imgA, imgT, maskF, VGA.TAG_SEGNALE) === 0
    );
    check("nearest-neighbor a blocchi uniformi", blocchiUniformi(bufA.indice, amb.rgb, scala));
    check(
      "canvas finale ancora in palette con tutti gli effetti",
      VGA.presenta.fuoriPalette(imgT, amb.rgb) === 0
    );

    var mossa = VGA.camera.passo(amb.cam0, { avanti: 1 }, 0.25, amb.mondo.solido);
    check("avanti verso est aumenta x", mossa.x > amb.cam0.x);
    var aSinistra = VGA.camera.passo(amb.cam0, { strafeSx: 1 }, 0.25, amb.mondo.solido);
    check("A trasla a sinistra (y diminuisce guardando a est)", aSinistra.y < amb.cam0.y);
    var aDestra = VGA.camera.passo(amb.cam0, { strafeDx: 1 }, 0.25, amb.mondo.solido);
    check("D trasla a destra (y aumenta guardando a est)", aDestra.y > amb.cam0.y);
    var girata = VGA.camera.copia(amb.cam0);
    VGA.camera.ruota(girata, Math.PI / 2);
    check("ruota a sinistra da est verso nord", girata.dirY < -0.9 && Math.abs(girata.dirX) < 0.05);
    var tornata = VGA.camera.copia(mossa);
    VGA.camera.ripristina(tornata, amb.cam0);
    check("reset esatto della posa", VGA.camera.identica(tornata, amb.cam0));

    var nelMuro = VGA.camera.passo(
      VGA.camera.daDirezione(2.7, 8.5, "W"),
      { avanti: 1 },
      1,
      amb.mondo.solido
    );
    check("la collisione non attraversa il muro", nelMuro.x > 1.2);

    if (opts.canvas && typeof opts.canvas.getContext === "function") {
      VGA.presenta.sulCanvas(opts.canvas, imgB, scala);
      var letti = opts.canvas.getContext("2d", { willReadFrequently: true }).getImageData(
        0,
        0,
        opts.canvas.width,
        opts.canvas.height
      ).data;
      var diversiDalCanvas = 0;
      for (i = 0; i < imgB.length; i += 4) {
        if (letti[i] !== imgB[i] || letti[i + 1] !== imgB[i + 1] || letti[i + 2] !== imgB[i + 2]) {
          diversiDalCanvas++;
        }
      }
      var fuoriCanvas = VGA.presenta.fuoriPalette(letti, amb.rgb);
      check("readback del canvas coincide col presentatore", diversiDalCanvas === 0, {
        pixel: diversiDalCanvas,
      });
      check("readback del canvas dentro la palette", fuoriCanvas === 0, { fuori: fuoriCanvas });
    }

    return {
      ok: ok,
      prove: prove,
      scala: scala,
      campione: amb.campione || "sintetico",
      conteggi: {
        fuoriPalette: fuori,
        differenzeAA: diffAA,
        differenzeABAreaIlluminata: diffLuce,
        differenzeHud: diffHud,
        differenzeControllo: diffCtrl,
        differenzeChiave: diffChiave,
        differenzeSegnaletica: diffSegnale,
        pixelNicchia: statsA.nicchia,
        pixelPorta: statsA.porta,
        pixelPilastro: statsA.pilastro,
        pixelControllo: statsA.controllo,
        pixelChiave: statsA.chiave,
        pixelSegnaletica: statsA.segnaletica,
        pixelIlluminati: statsA.illuminati,
        pixelNicchiaRitorno: statsA2.nicchia,
      },
      pose: { x: cam.x, y: cam.y, dirX: cam.dirX, dirY: cam.dirY },
      tempo: VGA.TEMPO_ZERO,
    };
  }

  function misura(opts) {
    opts = opts || {};
    var frames = opts.frames || 160;
    var warmup = opts.warmup || 40;
    var amb = opts.amb || ambiente();
    var scala = opts.scala || VGA.SCALA;
    var cam = VGA.camera.copia(amb.cam0);
    var bufA = VGA.raycast.creaBuffer();
    var bufB = VGA.raycast.creaBuffer();
    var imgA = VGA.presenta.creaImmagine(scala);
    var imgB = VGA.presenta.creaImmagine(scala);
    var spenti = VGA.effetti.spenti();
    var tutti = { distanza: true, luce: true, occlusione: true, lampo: true };
    function fotogramma() {
      VGA.raycast.render(opzioniRender(amb, bufA, cam, spenti, VGA.TEMPO_LAMPO));
      VGA.raycast.render(opzioniRender(amb, bufB, cam, tutti, VGA.TEMPO_LAMPO));
      VGA.presenta.ingrandisci(bufA.indice, amb.rgb, scala, imgA);
      VGA.presenta.ingrandisci(bufB.indice, amb.rgb, scala, imgB);
    }
    var i;
    for (i = 0; i < warmup; i++) fotogramma();
    var campioni = [];
    for (i = 0; i < frames; i++) {
      var t0 = performance.now();
      fotogramma();
      campioni.push(performance.now() - t0);
    }
    return {
      frames: frames,
      warmup: warmup,
      scala: scala,
      medianaMs: mediana(campioni),
      p95Ms: p95(campioni),
      minMs: Math.min.apply(null, campioni),
      maxMs: Math.max.apply(null, campioni),
      campione: amb.campione || "sintetico",
      nota: "Tempi del laboratorio nel browser o in Node, non di ECWolf.",
    };
  }

  VGA.verifica = {
    ambiente: ambiente,
    esegui: esegui,
    misura: misura,
  };
})(typeof globalThis !== "undefined" ? globalThis : this);
