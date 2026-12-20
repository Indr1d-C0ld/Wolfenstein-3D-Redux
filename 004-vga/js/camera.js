(function (root) {
  "use strict";

  var VGA = root.VGA;
  var FOV = 0.85;
  var VETTORI = {
    N: [0, -1],
    E: [1, 0],
    S: [0, 1],
    W: [-1, 0],
  };

  function daDirezione(x, y, dir) {
    var d = VETTORI[dir] || VETTORI.E;
    return {
      x: x,
      y: y,
      dirX: d[0],
      dirY: d[1],
      planeX: -d[1] * FOV,
      planeY: d[0] * FOV,
    };
  }

  function daMappa(m) {
    return daDirezione(m.spawn.x + 0.5, m.spawn.y + 0.5, m.spawn.dir);
  }

  function copia(cam) {
    return {
      x: cam.x,
      y: cam.y,
      dirX: cam.dirX,
      dirY: cam.dirY,
      planeX: cam.planeX,
      planeY: cam.planeY,
    };
  }

  function ripristina(cam, iniziale) {
    cam.x = iniziale.x;
    cam.y = iniziale.y;
    cam.dirX = iniziale.dirX;
    cam.dirY = iniziale.dirY;
    cam.planeX = iniziale.planeX;
    cam.planeY = iniziale.planeY;
    return cam;
  }

  /** ang > 0 = svolta a sinistra (verso nord se si guarda a est). */
  function ruota(cam, ang) {
    var c = Math.cos(ang);
    var s = Math.sin(ang);
    var dx = cam.dirX;
    var dy = cam.dirY;
    cam.dirX = dx * c + dy * s;
    cam.dirY = -dx * s + dy * c;
    var px = cam.planeX;
    var py = cam.planeY;
    cam.planeX = px * c + py * s;
    cam.planeY = -px * s + py * c;
    return cam;
  }

  function bloccato(x, y, r, solido) {
    var punti = [
      [x - r, y - r],
      [x + r, y - r],
      [x - r, y + r],
      [x + r, y + r],
      [x, y],
    ];
    var i, cx, cy;
    for (i = 0; i < punti.length; i++) {
      cx = Math.floor(punti[i][0]);
      cy = Math.floor(punti[i][1]);
      if (cx < 0 || cy < 0 || cx > 63 || cy > 63) return true;
      if (solido[cy * 64 + cx]) return true;
    }
    return false;
  }

  /**
   * FPS, non inseguimento: A/D traslano, Q e le frecce ruotano.
   * input: avanti, indietro, strafeSx, strafeDx, ruotaSx, ruotaDx (0 o 1).
   * Non muta la camera di partenza: ne restituisce una nuova.
   */
  function passo(cam, input, dt, solido) {
    var next = copia(cam);
    var turn = ((input.ruotaSx || 0) - (input.ruotaDx || 0)) * 1.7 * dt;
    if (turn !== 0) ruota(next, turn);
    var move = ((input.avanti || 0) - (input.indietro || 0)) * 2.2 * dt;
    var strafe = ((input.strafeDx || 0) - (input.strafeSx || 0)) * 1.8 * dt;
    var dirL = Math.hypot(next.dirX, next.dirY) || 1;
    var fx = next.dirX / dirL;
    var fy = next.dirY / dirL;
    var pL = Math.hypot(next.planeX, next.planeY) || 1;
    var rx = next.planeX / pL;
    var ry = next.planeY / pL;
    var dx = fx * move + rx * strafe;
    var dy = fy * move + ry * strafe;
    var r = 0.2;
    var nx = next.x + dx;
    if (!bloccato(nx, next.y, r, solido)) next.x = nx;
    var ny = next.y + dy;
    if (!bloccato(next.x, ny, r, solido)) next.y = ny;
    return next;
  }

  function etichetta(cam) {
    var ang = Math.atan2(cam.dirY, cam.dirX);
    var deg = ((ang * 180) / Math.PI + 360) % 360;
    var nomi = ["E", "SE", "S", "SO", "O", "NO", "N", "NE"];
    var i = Math.round(deg / 45) % 8;
    return nomi[i] + " " + deg.toFixed(0) + "°";
  }

  function identica(a, b) {
    return (
      a.x === b.x &&
      a.y === b.y &&
      a.dirX === b.dirX &&
      a.dirY === b.dirY &&
      a.planeX === b.planeX &&
      a.planeY === b.planeY
    );
  }

  VGA.camera = {
    FOV: FOV,
    daDirezione: daDirezione,
    daMappa: daMappa,
    copia: copia,
    ripristina: ripristina,
    ruota: ruota,
    passo: passo,
    etichetta: etichetta,
    identica: identica,
  };
})(typeof globalThis !== "undefined" ? globalThis : this);
