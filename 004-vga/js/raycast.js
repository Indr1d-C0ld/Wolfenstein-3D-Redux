(function (root) {
  "use strict";

  var VGA = root.VGA;
  var EPS = 1e-3;

  function creaBuffer() {
    return {
      indice: new Uint8Array(VGA.W * VGA.H),
      tag: new Uint8Array(VGA.W * VGA.H),
      luce: new Uint8Array(VGA.W * VGA.H),
      z: new Float32Array(VGA.W),
    };
  }

  function paginaDi(mondo, pagine, x, y) {
    var c = mondo.mappa.tiles[y][x];
    if (c === "D") return pagine.porta;
    if (c === "S") return pagine.segreto;
    if (c === "X") return pagine.pilastro;
    if (mondo.nicchia[y * 64 + x]) return pagine.nicchia;
    if (mondo.controllo[y * 64 + x]) return pagine.controllo;
    return pagine.muro;
  }

  function disegnaSprite(buf, cam, sprite, wx, wy, tagSprite) {
    var sx = wx - cam.x;
    var sy = wy - cam.y;
    var inv = 1 / (cam.planeX * cam.dirY - cam.dirX * cam.planeY);
    var transX = inv * (cam.dirY * sx - cam.dirX * sy);
    var transY = inv * (-cam.planeY * sx + cam.planeX * sy);
    if (transY <= 0.2) return 0;
    var screenX = Math.floor((VGA.W / 2) * (1 + transX / transY));
    var sprH = Math.abs(Math.floor(VGA.VIEW_H / transY));
    if (sprH < 1) return 0;
    if (sprH > 1200) sprH = 1200;
    var drawW = Math.max(1, Math.floor((sprH * sprite.w) / sprite.h));
    var startX = Math.floor(screenX - drawW / 2);
    var startY = Math.floor((VGA.VIEW_H - sprH) / 2);
    var disegnati = 0;
    var stripe, x, texX, dy, y, texY, si, di;
    for (stripe = 0; stripe < drawW; stripe++) {
      x = startX + stripe;
      if (x < 0 || x >= VGA.W) continue;
      if (transY >= buf.z[x]) continue;
      texX = Math.floor((stripe * sprite.w) / drawW);
      if (texX < 0) texX = 0;
      if (texX >= sprite.w) texX = sprite.w - 1;
      for (dy = 0; dy < sprH; dy++) {
        y = startY + dy;
        if (y < 0 || y >= VGA.VIEW_H) continue;
        texY = Math.floor((dy * sprite.h) / sprH);
        if (texY < 0) texY = 0;
        if (texY >= sprite.h) texY = sprite.h - 1;
        si = texY * sprite.w + texX;
        if (!sprite.maschera[si]) continue;
        di = y * VGA.W + x;
        buf.indice[di] = sprite.indice[si];
        buf.tag[di] = tagSprite;
        buf.luce[di] = 0;
        disegnati++;
      }
    }
    return disegnati;
  }

  function render(o) {
    var buf = o.buf;
    var idx = buf.indice;
    var tag = buf.tag;
    var luce = buf.luce;
    var z = buf.z;
    var cam = o.cam;
    var mondo = o.mondo;
    var eff = o.effetti;
    var lut = o.lut;
    var muri = o.muri;
    var pagine = o.pagine;
    var flash = eff.lampo ? VGA.effetti.lampo(o.tempo) : 0;
    var stats = {
      nicchia: 0,
      porta: 0,
      pilastro: 0,
      controllo: 0,
      chiave: 0,
      segnaletica: 0,
      muro: 0,
      illuminati: 0,
    };
    var y, x, inten, col, row, i;
    var soffitto = mondo.ui ? mondo.ui[34] : 34;
    var pavimento = mondo.ui ? mondo.ui[43] : 43;

    for (y = 0; y < VGA.VIEW_H; y++) {
      inten = VGA.effetti.intensitaOrizzonte(eff, y, flash);
      col = lut[(inten << 8) | (y < 80 ? soffitto : pavimento)];
      row = y * VGA.W;
      for (x = 0; x < VGA.W; x++) {
        idx[row + x] = col;
        tag[row + x] = VGA.TAG_MONDO;
        luce[row + x] = 0;
      }
    }

    var solido = mondo.solido;
    for (x = 0; x < VGA.W; x++) {
      var cameraX = (2 * x) / VGA.W - 1;
      var rayDirX = cam.dirX + cam.planeX * cameraX;
      var rayDirY = cam.dirY + cam.planeY * cameraX;
      var mapX = Math.floor(cam.x);
      var mapY = Math.floor(cam.y);
      var deltaX = rayDirX === 0 ? 1e30 : Math.abs(1 / rayDirX);
      var deltaY = rayDirY === 0 ? 1e30 : Math.abs(1 / rayDirY);
      var stepX, stepY, sideDistX, sideDistY;
      if (rayDirX < 0) {
        stepX = -1;
        sideDistX = (cam.x - mapX) * deltaX;
      } else {
        stepX = 1;
        sideDistX = (mapX + 1 - cam.x) * deltaX;
      }
      if (rayDirY < 0) {
        stepY = -1;
        sideDistY = (cam.y - mapY) * deltaY;
      } else {
        stepY = 1;
        sideDistY = (mapY + 1 - cam.y) * deltaY;
      }
      var side = 0;
      var guard = 0;
      var hit = false;
      while (guard++ < 96) {
        if (sideDistX < sideDistY) {
          sideDistX += deltaX;
          mapX += stepX;
          side = 0;
        } else {
          sideDistY += deltaY;
          mapY += stepY;
          side = 1;
        }
        if (mapX < 0 || mapY < 0 || mapX > 63 || mapY > 63) break;
        if (solido[mapY * 64 + mapX]) {
          hit = true;
          break;
        }
      }
      if (!hit) {
        z[x] = 1e6;
        continue;
      }
      var perp = side === 0 ? sideDistX - deltaX : sideDistY - deltaY;
      if (perp < 0.05) perp = 0.05;
      z[x] = perp;

      var faceX, faceY;
      if (side === 0) {
        faceX = rayDirX > 0 ? mapX : mapX + 1;
        faceY = cam.y + (faceX - cam.x) * (rayDirY / (rayDirX || 1e-12));
      } else {
        faceY = rayDirY > 0 ? mapY : mapY + 1;
        faceX = cam.x + (faceY - cam.y) * (rayDirX / (rayDirY || 1e-12));
      }
      var intoX = faceX + (side === 0 ? (rayDirX > 0 ? EPS : -EPS) : 0);
      var intoY = faceY + (side === 1 ? (rayDirY > 0 ? EPS : -EPS) : 0);

      var wallX = side === 0 ? faceY : faceX;
      wallX -= Math.floor(wallX);
      var texX = Math.floor(wallX * VGA.TEX);
      if ((side === 0 && rayDirX > 0) || (side === 1 && rayDirY < 0)) texX = VGA.TEX - 1 - texX;
      if (texX < 0) texX = 0;
      if (texX > 63) texX = 63;

      var pag = paginaDi(mondo, pagine, mapX, mapY) | 0;
      if (pag < 0) pag = 0;
      if (pag > VGA.PAGINE - 1) pag = VGA.PAGINE - 1;
      var cella = mondo.mappa.tiles[mapY][mapX];
      var eControllo = mondo.controllo[mapY * 64 + mapX] === 1;
      var tagMuro = eControllo ? VGA.TAG_CONTROLLO : VGA.TAG_MONDO;

      var contrib = VGA.effetti.contributo(faceX, faceY, mondo.luci, mondo.raggio);
      var occluso = false;
      if (eff.occlusione && mondo.luci.length) {
        var L0 = mondo.luci[0];
        // Con più sorgenti, ombra e luce usano la stessa lampada dominante.
        if (mondo.luci.length > 1) {
          var best = Infinity;
          for (var li=0; li<mondo.luci.length; li++) {
            var l = mondo.luci[li];
            var d2 = (faceX-l.x-0.5)**2 + (faceY-l.y-0.5)**2;
            if (d2 < best) { L0=l; best=d2; }
          }
        }
        occluso = VGA.effetti.segmentoOccluso(
          L0.x + 0.5,
          L0.y + 0.5,
          intoX,
          intoY,
          solido
        );
      }
      inten = VGA.effetti.intensita({
        effetti: eff,
        dist: perp,
        contrib: contrib,
        occluso: occluso,
        lampo: flash,
      });

      var lineH = Math.floor(VGA.VIEW_H / perp);
      if (lineH < 1) lineH = 1;
      var drawStart = Math.floor(-lineH / 2 + VGA.VIEW_H / 2);
      var drawEnd = Math.floor(lineH / 2 + VGA.VIEW_H / 2);
      if (drawStart < 0) drawStart = 0;
      if (drawEnd >= VGA.VIEW_H) drawEnd = VGA.VIEW_H - 1;
      var step = VGA.TEX / lineH;
      var texPos = (drawStart - VGA.VIEW_H / 2 + lineH / 2) * step;
      var base = pag * VGA.PAGINA + texX * VGA.TEX;
      var illuminato = contrib > 0 ? 1 : 0;

      for (y = drawStart; y <= drawEnd; y++) {
        var texY = Math.floor(texPos) & 63;
        texPos += step;
        var campione = muri[base + texY];
        i = y * VGA.W + x;
        idx[i] = lut[(inten << 8) | campione];
        tag[i] = tagMuro;
        luce[i] = illuminato;
        if (illuminato) stats.illuminati++;
        if (cella === "D") stats.porta++;
        else if (cella === "X") stats.pilastro++;
        else if (eControllo) stats.controllo++;
        else if (mondo.nicchia[mapY * 64 + mapX]) stats.nicchia++;
        else stats.muro++;
      }
    }

    var chiave = o.spriteChiave;
    var segnale = o.spriteSegnale;
    stats.chiave = disegnaSprite(
      buf,
      cam,
      chiave,
      mondo.mappa.key.x + 0.5,
      mondo.mappa.key.y + 0.5,
      VGA.TAG_CHIAVE
    );
    if (mondo.segnaletica && segnale) {
      stats.segnaletica = disegnaSprite(
        buf,
        cam,
        segnale,
        mondo.segnaletica.x + 0.5,
        mondo.segnaletica.y + 0.5,
        VGA.TAG_SEGNALE
      );
    }
    VGA.hud.disegna(buf);
    if (mondo.ui) {
      for (i = 0; i < tag.length; i++) {
        if (tag[i] === VGA.TAG_HUD || tag[i] === VGA.TAG_CHIAVE || tag[i] === VGA.TAG_SEGNALE)
          idx[i] = mondo.ui[idx[i]];
      }
    }
    return stats;
  }

  VGA.raycast = {
    creaBuffer: creaBuffer,
    render: render,
    paginaDi: paginaDi,
  };
})(typeof globalThis !== "undefined" ? globalThis : this);
