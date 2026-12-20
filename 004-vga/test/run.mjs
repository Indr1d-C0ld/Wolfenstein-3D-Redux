import fs from "node:fs";
import path from "node:path";
import vm from "node:vm";
import { performance } from "node:perf_hooks";
import { fileURLToPath } from "node:url";

const qui = path.dirname(fileURLToPath(import.meta.url));
const radice = path.resolve(qui, "..");

const contesto = {
  console,
  performance,
  Uint8Array,
  Uint8ClampedArray,
  Float32Array,
  Math,
  JSON,
  Set,
  Number,
  String,
  Object,
  Array,
  Infinity,
};
contesto.globalThis = contesto;
vm.createContext(contesto);

const file = [
  "js/util.js",
  "js/palette.js",
  "js/texture.js",
  "js/mappa.js",
  "js/effetti.js",
  "js/camera.js",
  "js/presenta.js",
  "js/hud.js",
  "js/raycast.js",
  "js/verifica.js",
];

for (const relativo of file) {
  const codice = fs.readFileSync(path.join(radice, relativo), "utf8");
  vm.runInContext(codice, contesto, { filename: relativo });
}

const jsonPath = path.join(radice, "data", "mappa.json");
const generata = contesto.VGA.mappa.crea();
if (!fs.existsSync(jsonPath)) {
  fs.mkdirSync(path.dirname(jsonPath), { recursive: true });
  fs.writeFileSync(jsonPath, JSON.stringify(generata, null, 2) + "\n");
}
const jsonTesto = fs.readFileSync(jsonPath, "utf8");

const amb = contesto.VGA.verifica.ambiente();
const report = contesto.VGA.verifica.esegui({
  scala: contesto.VGA.SCALA,
  amb,
  jsonTesto,
});
const tempi = contesto.VGA.verifica.misura({
  frames: 160,
  warmup: 40,
  scala: contesto.VGA.SCALA,
  amb,
});

const esito = {
  ok: report.ok,
  quando: new Date().toISOString(),
  motore: "node " + process.version,
  piattaforma: process.platform + " " + process.arch,
  campione: "sintetico",
  nonEcwolf: true,
  conteggi: report.conteggi,
  pose: report.pose,
  tempoScena: report.tempo,
  prove: report.prove,
  tempi,
  leggibilita:
    "Nicchia, porta, pilastro, chiave, segnaletica e parete di controllo sono nel campo iniziale. HUD e targa restano a intensità neutra.",
  artefatti:
    "Pavimento e soffitto non ricevono la luce locale. Il lampo è un impulso sinusoidale, non un bagliore additivo fuori palette. Nessun filtro CSS sul framebuffer.",
  proveMancanti: [
    "Nessun collaudo del binario ECWolf.",
    "Nessun gamepal.dac o pareti.idx reale in dotazione: la validazione usa buffer costruiti dal test.",
    "La giocabilità logica completa è della fase 005.",
  ],
};

const dirRisultati = path.join(radice, "risultati");
fs.mkdirSync(dirRisultati, { recursive: true });
fs.writeFileSync(path.join(dirRisultati, "prove.json"), JSON.stringify(esito, null, 2));

const fallite = report.prove.filter((p) => !p.ok);
if (fallite.length) {
  console.error(fallite.map((p) => p.nome + " " + JSON.stringify(p)).join("\n"));
  console.error("FALLITE", fallite.length, "di", report.prove.length);
  process.exit(1);
}

console.log(
  "OK",
  report.prove.length,
  "prove.",
  "Fuori palette",
  report.conteggi.fuoriPalette,
  "A/A",
  report.conteggi.differenzeAA,
  "A/B luce",
  report.conteggi.differenzeABAreaIlluminata,
  "HUD",
  report.conteggi.differenzeHud,
  "controllo",
  report.conteggi.differenzeControllo
);
console.log(
  "Tempi mediana",
  tempi.medianaMs.toFixed(3),
  "ms p95",
  tempi.p95Ms.toFixed(3),
  "ms su",
  tempi.frames,
  "frame"
);
