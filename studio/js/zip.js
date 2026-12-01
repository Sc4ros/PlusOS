// PlusOS Studio : écriture d'une archive .zip dans le navigateur.
//
// Fichiers « stockés » (sans compression) : les .g3a se compressent mal et le
// format reste très simple. Noms en UTF-8 (drapeau 0x0800).
(function (root) {
  "use strict";

  var CRC_TABLE = (function () {
    var t = new Uint32Array(256);
    for (var n = 0; n < 256; n++) {
      var c = n;
      for (var k = 0; k < 8; k++) c = c & 1 ? 0xedb88320 ^ (c >>> 1) : c >>> 1;
      t[n] = c >>> 0;
    }
    return t;
  })();

  function crc32(bytes) {
    var c = 0xffffffff;
    for (var i = 0; i < bytes.length; i++) c = CRC_TABLE[(c ^ bytes[i]) & 0xff] ^ (c >>> 8);
    return (c ^ 0xffffffff) >>> 0;
  }

  function utf8(s) {
    return new TextEncoder().encode(s);
  }

  // Date et heure au format MS-DOS.
  function dosTime(d) {
    return {
      time: (d.getHours() << 11) | (d.getMinutes() << 5) | (d.getSeconds() >> 1),
      date: ((d.getFullYear() - 1980) << 9) | ((d.getMonth() + 1) << 5) | d.getDate(),
    };
  }

  // files : [{ name: "PLUSOS.CFG", data: Uint8Array | string }]
  // Retourne un Uint8Array contenant l'archive.
  function makeZip(files, when) {
    var dt = dosTime(when || new Date());
    var parts = [];
    var central = [];
    var offset = 0;

    files.forEach(function (f) {
      var data = typeof f.data === "string" ? utf8(f.data) : f.data;
      var name = utf8(f.name);
      var crc = crc32(data);

      var h = new DataView(new ArrayBuffer(30));
      h.setUint32(0, 0x04034b50, true);
      h.setUint16(4, 20, true);          // version nécessaire
      h.setUint16(6, 0x0800, true);      // noms en UTF-8
      h.setUint16(8, 0, true);           // stocké
      h.setUint16(10, dt.time, true);
      h.setUint16(12, dt.date, true);
      h.setUint32(14, crc, true);
      h.setUint32(18, data.length, true);
      h.setUint32(22, data.length, true);
      h.setUint16(26, name.length, true);
      h.setUint16(28, 0, true);
      parts.push(new Uint8Array(h.buffer), name, data);

      var c = new DataView(new ArrayBuffer(46));
      c.setUint32(0, 0x02014b50, true);
      c.setUint16(4, 20, true);          // créé par
      c.setUint16(6, 20, true);
      c.setUint16(8, 0x0800, true);
      c.setUint16(10, 0, true);
      c.setUint16(12, dt.time, true);
      c.setUint16(14, dt.date, true);
      c.setUint32(16, crc, true);
      c.setUint32(20, data.length, true);
      c.setUint32(24, data.length, true);
      c.setUint16(28, name.length, true);
      // extra, commentaire, disque, attributs internes et externes : 0
      c.setUint32(42, offset, true);
      central.push(new Uint8Array(c.buffer), name);

      offset += 30 + name.length + data.length;
    });

    var centralSize = central.reduce(function (s, p) { return s + p.length; }, 0);
    var e = new DataView(new ArrayBuffer(22));
    e.setUint32(0, 0x06054b50, true);
    e.setUint16(8, files.length, true);
    e.setUint16(10, files.length, true);
    e.setUint32(12, centralSize, true);
    e.setUint32(16, offset, true);

    var all = parts.concat(central, [new Uint8Array(e.buffer)]);
    var total = all.reduce(function (s, p) { return s + p.length; }, 0);
    var out = new Uint8Array(total);
    var pos = 0;
    all.forEach(function (p) { out.set(p, pos); pos += p.length; });
    return out;
  }

  var api = { makeZip: makeZip, crc32: crc32 };
  if (typeof module !== "undefined" && module.exports) module.exports = api;
  else root.PlusZip = api;
})(this);
