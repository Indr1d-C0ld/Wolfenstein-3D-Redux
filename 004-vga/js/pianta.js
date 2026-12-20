(function (root) {
  "use strict";

  var VGA = root.VGA;

  var COLORI = {
    "#": "#2a241c",
    ".": "#3c3428",
    D: "#e0a04a",
    S: "#8ea36a",
    X: "#a85a42",
  };

  function disegna(canvas, mappa, cam, cam0) {
    var s = 5;
    var lato = 64 * s;
    if (canvas.width !== lato) canvas.width = lato;
    if (canvas.height !== lato) canvas.height = lato;
    var ctx = canvas.getContext("2d");
    ctx.imageSmoothingEnabled = false;
    var y, x, c, i;
    for (y = 0; y < 64; y++) {
      for (x = 0; x < 64; x++) {
        c = mappa.tiles[y][x];
        ctx.fillStyle = COLORI[c] || "#3c3428";
        ctx.fillRect(x * s, y * s, s, s);
      }
    }
    function punto(px, py, colore) {
      ctx.fillStyle = colore;
      ctx.fillRect(px * s + 1, py * s + 1, s - 2, s - 2);
    }
    for (i = 0; i < mappa.entities.length; i++) {
      var e = mappa.entities[i];
      var col = "#c7c0b0";
      if (e.type === "light") col = "#efe6a4";
      else if (e.type === "ammo") col = "#d7c07a";
      else if (e.type === "health") col = "#d27a6a";
      else if (e.type === "enemy") col = "#8d4638";
      else if (e.type === "reward") col = "#7f93a8";
      punto(e.x, e.y, col);
    }
    punto(mappa.objective.x, mappa.objective.y, "#8eb4c6");
    punto(mappa.exit.x, mappa.exit.y, "#d07a62");
    punto(mappa.key.x, mappa.key.y, "#f0cc62");

    function cono(origine, colore) {
      ctx.strokeStyle = colore;
      ctx.beginPath();
      ctx.moveTo(origine.x * s, origine.y * s);
      var iR, angX, angY, len;
      for (iR = -1; iR <= 1; iR++) {
        angX = origine.dirX + origine.planeX * iR;
        angY = origine.dirY + origine.planeY * iR;
        len = Math.hypot(angX, angY) || 1;
        ctx.moveTo(origine.x * s, origine.y * s);
        ctx.lineTo((origine.x + (angX / len) * 7) * s, (origine.y + (angY / len) * 7) * s);
      }
      ctx.stroke();
    }

    if (cam0) cono(cam0, "#8d8374");
    if (cam) {
      cono(cam, "#f4eee4");
      ctx.fillStyle = "#f4eee4";
      ctx.beginPath();
      ctx.arc(cam.x * s, cam.y * s, 2.2, 0, Math.PI * 2);
      ctx.fill();
    }
  }

  VGA.pianta = { disegna: disegna };
})(typeof globalThis !== "undefined" ? globalThis : this);
