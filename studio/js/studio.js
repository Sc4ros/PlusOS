// PlusOS Studio : choix des jeux, jauge de place et fabrication du zip.
(function () {
  "use strict";
  var data = window.PLUSOS_CATALOG;
  if (!data) return;
  var $ = function (id) { return document.getElementById(id); };

  // Choix gardés d'une visite à l'autre (seulement dans ce navigateur).
  var saved = {};
  try { saved = JSON.parse(localStorage.getItem("plusos-studio") || "{}"); } catch (e) { saved = {}; }
  function remember() {
    try {
      localStorage.setItem("plusos-studio", JSON.stringify({
        hidden: hiddenIds(), lite: $("opt-lite").checked, g3a: $("opt-g3a").checked, secret: $("secret").value,
      }));
    } catch (e) { /* stockage indisponible : tant pis */ }
  }

  function fmt(n) {
    if (n >= 1e6) return (n / 1e6).toFixed(2).replace(".", ",") + " Mo";
    return Math.max(1, Math.round(n / 1e3)) + " Ko";
  }

  var box = $("pick-games");
  var hiddenBefore = saved.hidden || [];
  data.games.forEach(function (g) {
    var label = document.createElement("label");
    label.className = "pick";
    var input = document.createElement("input");
    input.type = "checkbox";
    input.value = g.save_id;
    input.checked = hiddenBefore.indexOf(g.save_id) < 0;
    var img;
    if (g.image) { img = document.createElement("img"); img.src = g.image; img.alt = ""; img.loading = "lazy"; }
    else { img = document.createElement("div"); img.className = "ph"; }
    var span = document.createElement("span");
    span.textContent = g.name.fr;
    label.append(input, img, span);
    box.appendChild(label);
  });

  var extras = $("list-extras");
  data.courses.forEach(function (c) {
    var li = document.createElement("li"); li.textContent = "Fiche : " + c.title; extras.appendChild(li);
  });
  data.tools.forEach(function (t) {
    var li = document.createElement("li"); li.textContent = "Outil : " + t.name.fr; extras.appendChild(li);
  });

  if (typeof saved.lite === "boolean") $("opt-lite").checked = saved.lite;
  if (typeof saved.g3a === "boolean") $("opt-g3a").checked = saved.g3a;
  if (typeof saved.secret === "string") $("secret").value = saved.secret;

  function hiddenIds() {
    return Array.prototype.filter.call(box.querySelectorAll("input"), function (i) { return !i.checked; })
      .map(function (i) { return i.value; });
  }

  // Liste des fichiers du pack : { name, size, url? , text? }
  function plan() {
    var files = [];
    var useG3a = $("opt-g3a").checked, useLite = $("opt-lite").checked;
    var secret = PlusCfg.checkSecret($("secret").value);
    var hidden = hiddenIds();
    if (useG3a) {
      if (data.g3a) files.push({ name: "PlusOS_cw.g3a", size: data.g3a.size, url: data.g3a.file });
      var cfg = PlusCfg.makeCfg(hidden, secret.ok ? secret.keys : []);
      files.push({ name: "PLUSOS.CFG", text: cfg, size: new TextEncoder().encode(cfg).length });
    }
    if (useLite) {
      data.lite.forEach(function (f) { files.push({ name: "lite/" + f.name, size: f.size, url: f.file }); });
    }
    var readme = PlusCfg.makeReadme({ version: data.version, g3a: useG3a, lite: useLite, hiddenCount: hidden.length });
    files.push({ name: "LISEZMOI.txt", text: readme, size: readme.length });
    return { files: files, secret: secret, useG3a: useG3a, useLite: useLite, hidden: hidden };
  }

  function render() {
    var p = plan();
    var total = p.files.reduce(function (s, f) { return s + f.size; }, 0);
    var pct = Math.min(100, total * 100 / data.storage_bytes);
    $("gauge").style.width = Math.max(pct, 0.5) + "%";
    $("gauge-box").setAttribute("aria-label", "Place utilisée : " + pct.toFixed(1) + " %");
    $("size-used").textContent = fmt(total) + " (" + pct.toFixed(1).replace(".", ",") + " %)";
    var ul = $("files");
    ul.textContent = "";
    p.files.forEach(function (f) {
      var li = document.createElement("li");
      var a = document.createElement("span"); a.textContent = f.name;
      var b = document.createElement("span"); b.textContent = fmt(f.size);
      li.append(a, b);
      ul.appendChild(li);
    });
    $("secret-error").textContent = p.secret.ok ? "" : p.secret.error;
    var problem = "";
    if (!p.useG3a && !p.useLite) problem = "Choisis au moins PlusOS ou PlusOS Lite.";
    else if (p.useG3a && !data.g3a) problem = "L'add-in n'est pas encore compilé sur ce site : prends PlusOS Lite, ou reviens plus tard.";
    else if (!p.secret.ok) problem = "Corrige le code secret.";
    $("dl-error").textContent = problem;
    $("download").disabled = !!problem;
    $("toggle-all").textContent = p.hidden.length === data.games.length ? "Tout cocher" : "Tout décocher";
    remember();
  }

  $("toggle-all").addEventListener("click", function () {
    var all = hiddenIds().length === data.games.length;
    box.querySelectorAll("input").forEach(function (i) { i.checked = all; });
    render();
  });
  document.querySelectorAll("input").forEach(function (i) { i.addEventListener("input", render); });

  $("download").addEventListener("click", function () {
    var p = plan();
    var btn = $("download");
    btn.disabled = true;
    btn.textContent = "Préparation…";
    Promise.all(p.files.map(function (f) {
      if (f.text !== undefined) return Promise.resolve({ name: f.name, data: f.text });
      return fetch(f.url).then(function (r) {
        if (!r.ok) throw new Error(f.name + " : " + r.status);
        return r.arrayBuffer();
      }).then(function (buf) { return { name: f.name, data: new Uint8Array(buf) }; });
    })).then(function (entries) {
      var zip = PlusZip.makeZip(entries);
      var url = URL.createObjectURL(new Blob([zip], { type: "application/zip" }));
      var a = document.createElement("a");
      a.href = url;
      a.download = "PlusOS-" + data.version + ".zip";
      document.body.appendChild(a);
      a.click();
      a.remove();
      setTimeout(function () { URL.revokeObjectURL(url); }, 10000);
    }).catch(function (e) {
      $("dl-error").textContent = "Téléchargement impossible (" + e.message + "). Si tu as ouvert le fichier directement, passe par le site en ligne.";
    }).then(function () {
      btn.textContent = "Télécharger le zip";
      render();
    });
  });

  render();
})();
