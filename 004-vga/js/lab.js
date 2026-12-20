(function (root) {
  "use strict";

  var VGA = root.VGA;

  function $(id) {
    return document.getElementById(id);
  }

  function avvia() {
    var amb = VGA.verifica.ambiente();
    var stato = {
      mappa: amb.mappa,
      mondo: amb.mondo,
      rgb: amb.rgb,
      lut: amb.lut,
      muri: amb.muri,
      pagine: { muro: 0, nicchia: 1, porta: 2, controllo: 3, pilastro: 4, segreto: 5 },
      pagina: 0,
      originePalette: "sintetica",
      origineTexture: "sintetica",
      sommaPalette: VGA.palette.somma(amb.rgb),
      effetti: VGA.effetti.spenti(),
      tempo: 0,
      fermo: false,
      cam: VGA.camera.copia(amb.cam0),
      cam0: VGA.camera.copia(amb.cam0),
      tasti: new Set(),
      chiave: amb.chiave,
      segnale: amb.segnale,
    };

    function campione() {
      return "palette " + stato.originePalette + ", texture " + stato.origineTexture;
    }
    function colori() {
      // I colori logici di HUD e sprite sono definiti nella palette sintetica.
      var originale = VGA.palette.sintetica();
      var ui = new Uint8Array(256);
      for (var i = 0; i < 256; i++)
        ui[i] = VGA.palette.piuVicino(stato.rgb, originale[i*3], originale[i*3+1], originale[i*3+2]);
      stato.mondo.ui = amb.mondo.ui = ui;
    }
    function usa(m, mondo, nome) {
      var cam = VGA.camera.daMappa(m);
      mondo.ui = amb.mondo.ui;
      stato.mappa = m;
      stato.mondo = mondo;
      stato.cam0 = cam;
      stato.cam = VGA.camera.copia(cam);
      stato.tempo = 0;
      stato.tasti.clear();
      $("origine-mappa").textContent = nome;
      $("report").textContent = $("stato-prova").textContent = "";
    }
    $("piano").onchange = async function () {
      var file = this.files[0];
      if (!file) return;
      this.value = "";
      try {
        if (file.size > 1048576) throw Error("File oltre 1 MiB");
        var m = JSON.parse(await file.text());
        var v = VGA.mappa.valida(m);
        if (!v.ok) throw Error(v.errori[0]);
        if (!["N","S","E","W"].includes(m.spawn.dir)) throw Error("Direzione errata");
        // Le estensioni locali di misura appartengono solo alla scena 004.
        delete m.extensions;
        usa(m, VGA.mappa.prepara(m), "Mappa importata · seme " + m.seed);
      } catch (e) {
        $("origine-mappa").textContent = "Mappa conservata. Importazione fallita. " + e.message;
      }
    };
    $("originale").onclick = function () {
      usa(amb.mappa, amb.mondo, "Stanza 004 di riferimento");
    };

    var bufA = VGA.raycast.creaBuffer();
    var bufB = VGA.raycast.creaBuffer();
    var imgA = VGA.presenta.creaImmagine(VGA.SCALA);
    var imgB = VGA.presenta.creaImmagine(VGA.SCALA);
    var canvasA = $("canvas-a");
    var canvasB = $("canvas-b");
    var ultimo = performance.now();

    function solido() {
      return stato.mondo.solido;
    }

    function opzioni(buf, effetti) {
      return {
        buf: buf,
        cam: stato.cam,
        mondo: stato.mondo,
        effetti: effetti,
        tempo: stato.tempo,
        lut: stato.lut,
        muri: stato.muri,
        pagine: stato.pagine,
        spriteChiave: stato.chiave,
        spriteSegnale: stato.segnale,
      };
    }

    function aggiornaIndicatore() {
      var pal =
        stato.originePalette === "sintetica"
          ? "palette sintetica originale di laboratorio"
          : "palette locale (gamepal.dac)";
      var tex =
        stato.origineTexture === "sintetica"
          ? "texture sintetiche originali"
          : "texture locali (pareti.idx)";
      $("indicatore").textContent =
        "Asset: " +
        pal +
        " · " +
        tex +
        ". Somma palette " +
        stato.sommaPalette +
        ".";
    }

    function aggiornaPose() {
      $("pose").textContent =
        "Posa " +
        stato.cam.x.toFixed(2) +
        ", " +
        stato.cam.y.toFixed(2) +
        " · " +
        VGA.camera.etichetta(stato.cam) +
        " · istante " +
        stato.tempo.toFixed(3) +
        " s" +
        (stato.fermo ? " (fermo)" : "");
    }

    function disegna() {
      VGA.raycast.render(opzioni(bufA, VGA.effetti.spenti()));
      VGA.raycast.render(opzioni(bufB, stato.effetti));
      VGA.presenta.ingrandisci(bufA.indice, stato.rgb, VGA.SCALA, imgA);
      VGA.presenta.ingrandisci(bufB.indice, stato.rgb, VGA.SCALA, imgB);
      VGA.presenta.sulCanvas(canvasA, imgA, VGA.SCALA);
      VGA.presenta.sulCanvas(canvasB, imgB, VGA.SCALA);
      var diff = VGA.presenta.contaDiversi(imgA, imgB);
      $("diff-live").textContent =
        "Differenze A/B sul canvas finale: " + diff + " pixel. Stessa posa, stesso istante.";
      VGA.pianta.disegna($("pianta"), stato.mappa, stato.cam, stato.cam0);
      disegnaPagina();
      aggiornaPose();
    }

    function disegnaPagina() {
      var cv = $("anteprima");
      var scala = 2;
      if (cv.width !== 64 * scala) {
        cv.width = 64 * scala;
        cv.height = 64 * scala;
      }
      var ctx = cv.getContext("2d");
      ctx.imageSmoothingEnabled = false;
      var img = ctx.createImageData(64 * scala, 64 * scala);
      var pagina = stato.pagina;
      var y, x, sy, sx, ind, o, riga;
      for (y = 0; y < 64; y++) {
        for (x = 0; x < 64; x++) {
          ind = stato.muri[VGA.indirizzo(pagina, x, y)];
          for (sy = 0; sy < scala; sy++) {
            riga = (y * scala + sy) * (64 * scala);
            for (sx = 0; sx < scala; sx++) {
              o = (riga + x * scala + sx) * 4;
              img.data[o] = stato.rgb[ind * 3];
              img.data[o + 1] = stato.rgb[ind * 3 + 1];
              img.data[o + 2] = stato.rgb[ind * 3 + 2];
              img.data[o + 3] = 255;
            }
          }
        }
      }
      ctx.putImageData(img, 0, 0);
    }

    function campoAttivo() {
      var el = document.activeElement;
      if (!el) return false;
      var tag = el.tagName;
      return tag === "INPUT" || tag === "SELECT" || tag === "TEXTAREA";
    }

    function inputDaTasti() {
      var t = stato.tasti;
      if (campoAttivo()) {
        return { avanti: 0, indietro: 0, strafeSx: 0, strafeDx: 0, ruotaSx: 0, ruotaDx: 0 };
      }
      return {
        avanti: t.has("KeyW") || t.has("ArrowUp") ? 1 : 0,
        indietro: t.has("KeyS") || t.has("ArrowDown") ? 1 : 0,
        strafeSx: t.has("KeyA") ? 1 : 0,
        strafeDx: t.has("KeyD") ? 1 : 0,
        ruotaSx: t.has("ArrowLeft") || t.has("KeyQ") ? 1 : 0,
        ruotaDx: t.has("ArrowRight") || t.has("KeyE") ? 1 : 0,
      };
    }

    function ripristina() {
      VGA.camera.ripristina(stato.cam, stato.cam0);
    }

    function impostaEffetti(e) {
      stato.effetti = {
        distanza: !!e.distanza,
        luce: !!e.luce,
        occlusione: !!e.occlusione,
        lampo: !!e.lampo,
      };
      ["distanza", "luce", "occlusione", "lampo"].forEach(function (id) {
        var b = $("fx-" + id);
        b.setAttribute("aria-pressed", stato.effetti[id] ? "true" : "false");
      });
    }

    function ciclo(now) {
      var dt = Math.min(0.05, (now - ultimo) / 1000);
      ultimo = now;
      if (!stato.fermo) stato.tempo += dt;
      stato.cam = VGA.camera.passo(stato.cam, inputDaTasti(), dt, solido());
      disegna();
      root.requestAnimationFrame(ciclo);
    }

    window.addEventListener("keydown", function (ev) {
      if (ev.code === "KeyR" && !campoAttivo()) {
        ev.preventDefault();
        ripristina();
        return;
      }
      if (!campoAttivo() && (ev.code === "ArrowUp" || ev.code === "ArrowDown" || ev.code === "ArrowLeft" || ev.code === "ArrowRight" || ev.code === "Space")) {
        ev.preventDefault();
      }
      stato.tasti.add(ev.code);
    });
    window.addEventListener("keyup", function (ev) {
      stato.tasti.delete(ev.code);
    });
    window.addEventListener("blur", function () {
      stato.tasti.clear();
    });

    function tieni(id, code) {
      var b = $(id);
      var giu = function (ev) {
        ev.preventDefault();
        stato.tasti.add(code);
      };
      var su = function () {
        stato.tasti.delete(code);
      };
      b.addEventListener("pointerdown", giu);
      b.addEventListener("pointerup", su);
      b.addEventListener("pointercancel", su);
      b.addEventListener("pointerleave", su);
      b.addEventListener("keydown", function (ev) {
        if (ev.code === "Enter" || ev.code === "Space") giu(ev);
      });
      b.addEventListener("keyup", su);
    }

    tieni("btn-avanti", "KeyW");
    tieni("btn-indietro", "KeyS");
    tieni("btn-sx", "KeyA");
    tieni("btn-dx", "KeyD");
    tieni("btn-rsx", "ArrowLeft");
    tieni("btn-rdx", "ArrowRight");
    $("btn-reset").addEventListener("click", ripristina);

    ["distanza", "luce", "occlusione", "lampo"].forEach(function (id) {
      $("fx-" + id).addEventListener("click", function () {
        stato.effetti[id] = !stato.effetti[id];
        this.setAttribute("aria-pressed", stato.effetti[id] ? "true" : "false");
      });
    });
    $("btn-classica").addEventListener("click", function () {
      impostaEffetti(VGA.effetti.spenti());
    });
    $("btn-solo-luce").addEventListener("click", function () {
      impostaEffetti({ distanza: false, luce: true, occlusione: false, lampo: false });
    });
    $("btn-tutti").addEventListener("click", function () {
      impostaEffetti({ distanza: true, luce: true, occlusione: true, lampo: true });
    });
    $("btn-ferma").addEventListener("click", function () {
      stato.fermo = !stato.fermo;
      this.setAttribute("aria-pressed", stato.fermo ? "true" : "false");
      this.textContent = stato.fermo ? "Riprendi il tempo" : "Ferma l'istante";
    });
    $("btn-zero").addEventListener("click", function () {
      stato.tempo = 0;
    });

    function messaggio(testo) {
      $("stato-asset").textContent = testo;
    }

    function leggiFile(input, done) {
      var file = input.files && input.files[0];
      if (!file) return;
      var reader = new FileReader();
      reader.onload = function () {
        done(new Uint8Array(reader.result), file.name);
      };
      reader.onerror = function () {
        messaggio("Lettura del file non riuscita. Stato precedente conservato.");
      };
      reader.readAsArrayBuffer(file);
    }

    $("file-dac").addEventListener("change", function () {
      leggiFile(this, function (bytes) {
        var prima = stato.rgb;
        var esito = VGA.palette.applicaDac({ rgb: stato.rgb, origine: stato.originePalette }, bytes);
        if (!esito.cambiato) {
          messaggio(esito.errore);
          return;
        }
        stato.rgb = esito.stato.rgb;
        colori();
        stato.originePalette = "locale";
        stato.lut = VGA.palette.costruisciRimappa(stato.rgb);
        stato.sommaPalette = VGA.palette.somma(stato.rgb);
        if (stato.rgb === prima) messaggio("Palette invariata.");
        aggiornaIndicatore();
        messaggio("gamepal.dac accettato (" + bytes.length + " byte). Nessun salvataggio.");
      });
    });

    $("file-idx").addEventListener("change", function () {
      leggiFile(this, function (bytes) {
        var esito = VGA.texture.applicaIdx({ muri: stato.muri, origine: stato.origineTexture }, bytes);
        if (!esito.cambiato) {
          messaggio(esito.errore);
          return;
        }
        stato.muri = esito.stato.muri;
        stato.origineTexture = "locale";
        aggiornaIndicatore();
        messaggio("pareti.idx accettato (" + bytes.length + " byte). Nessun salvataggio.");
      });
    });

    $("pagina").addEventListener("change", function () {
      var n = Number(this.value);
      var esito = VGA.texture.impostaPagina(stato.pagina, n);
      if (!esito.cambiato) {
        this.value = String(stato.pagina);
        messaggio(esito.errore);
        return;
      }
      stato.pagina = esito.pagina;
      messaggio("Pagina " + stato.pagina + " in anteprima.");
    });

    $("btn-applica").addEventListener("click", function () {
      var slot = $("slot").value;
      stato.pagine[slot] = stato.pagina;
      messaggio("Pagina " + stato.pagina + " applicata a " + $("slot").selectedOptions[0].textContent + ".");
    });

    function formattaProva(report) {
      var righe = report.prove.map(function (p) {
        return (p.ok ? "OK  " : "NO  ") + p.nome;
      });
      righe.push("");
      righe.push("Fuori palette: " + report.conteggi.fuoriPalette);
      righe.push("A/A: " + report.conteggi.differenzeAA);
      righe.push("A/B area illuminata: " + report.conteggi.differenzeABAreaIlluminata);
      righe.push("HUD: " + report.conteggi.differenzeHud);
      righe.push("Controllo: " + report.conteggi.differenzeControllo);
      righe.push("Campione: " + report.campione);
      return righe.join("\n");
    }

    $("btn-prova").addEventListener("click", function () {
      $("stato-prova").textContent = "Prova in corso…";
      root.setTimeout(function () {
        var report = verificaAttuale();
        $("report").textContent = formattaProva(report);
        $("stato-prova").textContent = report.ok ? "Stanza 004 · prova superata." : "Prova non superata. Vedi dettagli.";
      }, 30);
    });

    function verificaAttuale() {
      return VGA.verifica.esegui({
          scala: VGA.SCALA,
          amb: {
            campione: campione(),
            mappa: amb.mappa,
            rgb: stato.rgb,
            lut: stato.lut,
            muri: stato.muri,
            mondo: amb.mondo,
            pagine: stato.pagine,
            chiave: stato.chiave,
            segnale: stato.segnale,
            cam0: VGA.camera.copia(amb.cam0),
          },
          canvas: document.createElement("canvas"),
        });
    }

    $("btn-tempi").addEventListener("click", function () {
      $("stato-prova").textContent = "Misura in corso, la vista si ferma un attimo.";
      root.setTimeout(function () {
        var m = VGA.verifica.misura({
          frames: 160,
          warmup: 40,
          scala: VGA.SCALA,
          amb: {
            campione: campione(),
            mappa: stato.mappa,
            rgb: stato.rgb,
            lut: stato.lut,
            muri: stato.muri,
            mondo: stato.mondo,
            pagine: stato.pagine,
            chiave: stato.chiave,
            segnale: stato.segnale,
            cam0: stato.cam0,
          },
        });
        $("stato-prova").textContent =
          "Mediana " +
          m.medianaMs.toFixed(2) +
          " ms, p95 " +
          m.p95Ms.toFixed(2) +
          " ms su " +
          m.frames +
          " frame dopo " +
          m.warmup +
          " di riscaldamento. " +
          m.campione + ". " + m.nota;
      }, 30);
    });

    var ordine = $("ordine");
    VGA.effetti.ORDINE.forEach(function (passo, i) {
      var li = document.createElement("li");
      var strong = document.createElement("strong");
      strong.textContent = i + 1 + ". " + passo.titolo + ". ";
      li.appendChild(strong);
      li.appendChild(document.createTextNode(passo.testo));
      ordine.appendChild(li);
    });

    root.LAB = {
      ripristina: ripristina,
      stato: stato,
      esegui: function () {
        return verificaAttuale();
      },
    };
    root.__controlsTest = {
      getPose: function () {
        return {
          x: stato.cam.x,
          y: stato.cam.y,
          dirX: stato.cam.dirX,
          dirY: stato.cam.dirY,
        };
      },
      setKeys: function (codes) {
        stato.tasti = new Set(codes || []);
      },
      reset: ripristina,
    };

    aggiornaIndicatore();
    disegna();
    root.requestAnimationFrame(ciclo);
  }

  VGA.lab = { avvia: avvia };
  if (document.readyState === "loading") {
    document.addEventListener("DOMContentLoaded", avvia);
  } else {
    avvia();
  }
})(typeof globalThis !== "undefined" ? globalThis : this);
