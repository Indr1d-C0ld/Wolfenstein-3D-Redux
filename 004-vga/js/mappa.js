(function (root) {
  "use strict";

  var VGA = root.VGA;
  var CARATTERI = { "#": 1, ".": 1, D: 1, S: 1, X: 1 };
  var TIPI = { ammo: 1, health: 1, enemy: 1, reward: 1, decor: 1, light: 1 };
  var DIR = { N: 1, E: 1, S: 1, W: 1 };

  function grigliaVuota() {
    var righe = new Array(64);
    var y, x, riga;
    for (y = 0; y < 64; y++) {
      riga = new Array(64);
      for (x = 0; x < 64; x++) riga[x] = "#";
      righe[y] = riga;
    }
    return righe;
  }

  function intaglia(tiles, x, y, w, h) {
    var j, i;
    for (j = 0; j < h; j++) {
      for (i = 0; i < w; i++) tiles[y + j][x + i] = ".";
    }
  }

  /**
   * Stanza originale di laboratorio.
   * Origine nord-ovest, x a destra, y in basso.
   * Rettangoli: origine inclusa, larghezza e altezza in celle [x, x+w) × [y, y+h).
   * Il seme è nel contratto; la geometria è scritta qui, non sorteggiata.
   */
  function crea() {
    var tiles = grigliaVuota();
    var x;
    intaglia(tiles, 2, 2, 28, 16);
    intaglia(tiles, 10, 1, 5, 1);
    tiles[8][16] = "X";
    tiles[8][17] = "X";
    tiles[9][16] = "X";
    tiles[9][17] = "X";
    tiles[14][16] = "#";
    tiles[5][30] = "D";
    intaglia(tiles, 31, 4, 3, 8);
    tiles[15][30] = "S";
    intaglia(tiles, 31, 15, 1, 3);
    intaglia(tiles, 33, 12, 2, 22);
    intaglia(tiles, 32, 34, 16, 12);

    var controllo = [];
    for (x = 2; x <= 29; x++) controllo.push({ x: x, y: 18 });
    var nicchia = [{ x: 9, y: 1 }, { x: 15, y: 1 }];
    for (x = 10; x <= 14; x++) nicchia.push({ x: x, y: 0 });

    var righe = new Array(64);
    for (var y = 0; y < 64; y++) righe[y] = tiles[y].join("");

    return {
      schema: "wolf.piano.v1",
      generator: "1.0.0",
      seed: 42,
      attempt: 1,
      config: { version: 1 },
      tiles: righe,
      spawn: { x: 5, y: 5, dir: "E" },
      key: { x: 9, y: 7 },
      objective: { x: 38, y: 40 },
      exit: { x: 42, y: 45 },
      rooms: [
        { id: "r1", role: "start", x: 2, y: 2, w: 28, h: 16 },
        { id: "nicchia", role: "niche", x: 10, y: 1, w: 5, h: 1 },
        { id: "corridoio", role: "hall", x: 31, y: 4, w: 3, h: 8 },
        { id: "segreto", role: "secret", x: 31, y: 15, w: 1, h: 3 },
        { id: "passaggio", role: "hall", x: 33, y: 12, w: 2, h: 22 },
        { id: "r2", role: "objective", x: 32, y: 34, w: 16, h: 12 },
      ],
      entities: [
        { type: "ammo", x: 3, y: 6, amount: 8 },
        { type: "reward", x: 5, y: 7, costAmmo: 3 },
        { type: "light", x: 16, y: 4 },
        { type: "health", x: 24, y: 15, amount: 25 },
        { type: "decor", x: 20, y: 14 },
        { type: "enemy", x: 40, y: 38 },
      ],
      extensions: {
        lightRadius: 11,
        controlWall: controllo,
        nicheWalls: nicchia,
        signage: { x: 24, y: 4 },
        note: "Estensioni ignorabili dalla 005. Il raggio è in celle.",
      },
    };
  }

  function interoCella(n) {
    return typeof n === "number" && n === (n | 0) && n >= 0 && n <= 63;
  }

  function valida(m) {
    var errori = [];
    var y, x, c, i, k, p, usate, chiave, ent, stanza, contaD, contaS;
    if (!m || m.schema !== "wolf.piano.v1") errori.push("schema diverso da wolf.piano.v1");
    if (!m || typeof m.generator !== "string") errori.push("generator");
    if (!m || typeof m.seed !== "number") errori.push("seed");
    if (!m || typeof m.attempt !== "number") errori.push("attempt");
    if (!m || !m.config || m.config.version !== 1) errori.push("config.version");
    if (!m || !Array.isArray(m.tiles) || m.tiles.length !== 64) {
      errori.push("tiles deve avere 64 righe");
      return { ok: false, errori: errori };
    }
    contaD = 0;
    contaS = 0;
    for (y = 0; y < 64; y++) {
      if (typeof m.tiles[y] !== "string" || m.tiles[y].length !== 64) {
        errori.push("riga " + y + " non è lunga 64");
        continue;
      }
      for (x = 0; x < 64; x++) {
        c = m.tiles[y][x];
        if (!CARATTERI[c]) errori.push("carattere non ammesso in " + x + "," + y);
        if (c === "D") contaD++;
        if (c === "S") contaS++;
        if ((x === 0 || y === 0 || x === 63 || y === 63) && c !== "#") {
          errori.push("perimetro non solido in " + x + "," + y);
        }
      }
    }
    if (contaD !== 1) errori.push("la porta D deve essere unica, trovate " + contaD);
    if (contaS < 1) errori.push("manca l'ingresso segreto S");

    usate = Object.create(null);
    function rivendica(px, py, nome, pavimento) {
      if (!interoCella(px) || !interoCella(py)) {
        errori.push(nome + " fuori dalla mappa");
        return;
      }
      if (pavimento && m.tiles[py][px] !== ".") errori.push(nome + " non è su pavimento");
      chiave = px + "," + py;
      if (usate[chiave]) errori.push(nome + " sovrapposto a " + usate[chiave]);
      usate[chiave] = nome;
    }

    if (!m.spawn || !DIR[m.spawn.dir]) errori.push("direzione di spawn");
    else rivendica(m.spawn.x, m.spawn.y, "spawn", true);
    if (!m.key) errori.push("chiave assente");
    else rivendica(m.key.x, m.key.y, "chiave", true);
    if (!m.objective) errori.push("obiettivo assente");
    else rivendica(m.objective.x, m.objective.y, "obiettivo", true);
    if (!m.exit) errori.push("uscita assente");
    else rivendica(m.exit.x, m.exit.y, "uscita", true);

    if (!Array.isArray(m.entities)) errori.push("entities");
    else {
      for (i = 0; i < m.entities.length; i++) {
        ent = m.entities[i];
        if (!ent || !TIPI[ent.type]) errori.push("tipo entità " + i);
        else rivendica(ent.x, ent.y, ent.type + "#" + i, true);
        if (ent && (ent.type === "ammo" || ent.type === "health")) {
          if (typeof ent.amount !== "number" || ent.amount !== (ent.amount | 0) || ent.amount <= 0) {
            errori.push("quantità non positiva per " + ent.type);
          }
        }
        if (ent && ent.type === "reward") {
          if (typeof ent.costAmmo !== "number" || ent.costAmmo !== (ent.costAmmo | 0) || ent.costAmmo <= 0) {
            errori.push("costAmmo non positivo");
          }
        }
      }
    }

    if (!Array.isArray(m.rooms) || m.rooms.length < 1) errori.push("rooms");
    else {
      for (i = 0; i < m.rooms.length; i++) {
        stanza = m.rooms[i];
        if (!stanza || typeof stanza.id !== "string" || typeof stanza.role !== "string") {
          errori.push("stanza " + i);
          continue;
        }
        if (!interoCella(stanza.x) || !interoCella(stanza.y)) errori.push("origine stanza " + stanza.id);
        if (
          typeof stanza.w !== "number" ||
          typeof stanza.h !== "number" ||
          stanza.w !== (stanza.w | 0) ||
          stanza.h !== (stanza.h | 0) ||
          stanza.w <= 0 ||
          stanza.h <= 0
        ) {
          errori.push("dimensioni stanza " + stanza.id);
        } else if (stanza.x + stanza.w > 64 || stanza.y + stanza.h > 64) {
          errori.push("stanza fuori mappa " + stanza.id);
        }
      }
    }

    return { ok: errori.length === 0, errori: errori };
  }

  /** D e S sono attraversabili; # e X no. Serve a controllare la geometria, non le regole della 005. */
  function connessa(m) {
    var visto = new Uint8Array(64 * 64);
    var coda = [m.spawn.x, m.spawn.y];
    visto[m.spawn.y * 64 + m.spawn.x] = 1;
    var dir = [1, 0, -1, 0, 0, 1, 0, -1];
    var qi = 0;
    while (qi < coda.length) {
      var x = coda[qi++];
      var y = coda[qi++];
      var d;
      for (d = 0; d < 8; d += 2) {
        var nx = x + dir[d];
        var ny = y + dir[d + 1];
        if (nx < 0 || ny < 0 || nx > 63 || ny > 63) continue;
        var id = ny * 64 + nx;
        if (visto[id]) continue;
        var ch = m.tiles[ny][nx];
        if (ch === "#" || ch === "X") continue;
        visto[id] = 1;
        coda.push(nx, ny);
      }
    }
    function ok(p) {
      return !!(p && visto[p.y * 64 + p.x]);
    }
    var segreto = null;
    var yy, xx;
    for (yy = 0; yy < 64 && !segreto; yy++) {
      for (xx = 0; xx < 64; xx++) {
        if (m.tiles[yy][xx] === "S") {
          segreto = { x: xx, y: yy };
          break;
        }
      }
    }
    var entita = true;
    var i;
    for (i = 0; i < m.entities.length; i++) {
      if (!ok(m.entities[i])) entita = false;
    }
    return {
      chiave: ok(m.key),
      obiettivo: ok(m.objective),
      uscita: ok(m.exit),
      entita: entita,
      segreto: ok(segreto),
    };
  }

  function prepara(m) {
    var solido = new Uint8Array(64 * 64);
    var controllo = new Uint8Array(64 * 64);
    var nicchia = new Uint8Array(64 * 64);
    var y, x, c, i, p, ext;
    for (y = 0; y < 64; y++) {
      for (x = 0; x < 64; x++) {
        c = m.tiles[y][x];
        if (c === "#" || c === "X" || c === "D" || c === "S") solido[y * 64 + x] = 1;
      }
    }
    ext = m.extensions || {};
    var muriCtrl = ext.controlWall || [];
    for (i = 0; i < muriCtrl.length; i++) {
      p = muriCtrl[i];
      if (p.x >= 0 && p.y >= 0 && p.x < 64 && p.y < 64) controllo[p.y * 64 + p.x] = 1;
    }
    var muriNic = ext.nicheWalls || [];
    for (i = 0; i < muriNic.length; i++) {
      p = muriNic[i];
      if (p.x >= 0 && p.y >= 0 && p.x < 64 && p.y < 64) nicchia[p.y * 64 + p.x] = 1;
    }
    var luci = [];
    for (i = 0; i < m.entities.length; i++) {
      if (m.entities[i].type === "light") luci.push(m.entities[i]);
    }
    return {
      mappa: m,
      solido: solido,
      controllo: controllo,
      nicchia: nicchia,
      luci: luci,
      raggio: typeof ext.lightRadius === "number" ? ext.lightRadius : 8,
      segnaletica: ext.signage || null,
    };
  }

  function cella(m, x, y) {
    if (x < 0 || y < 0 || x > 63 || y > 63) return "#";
    return m.tiles[y][x];
  }

  function uguale(a, b) {
    return JSON.stringify(a) === JSON.stringify(b);
  }

  VGA.mappa = {
    crea: crea,
    valida: valida,
    connessa: connessa,
    prepara: prepara,
    cella: cella,
    uguale: uguale,
  };
})(typeof globalThis !== "undefined" ? globalThis : this);
