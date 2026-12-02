// PlusOS : catalogue de la page d'accueil (données de data/catalog.js).
(function () {
  "use strict";
  var data = window.PLUSOS_CATALOG;
  if (!data) return;

  function el(tag, attrs, children) {
    var e = document.createElement(tag);
    Object.keys(attrs || {}).forEach(function (k) {
      if (k === "text") e.textContent = attrs[k];
      else e.setAttribute(k, attrs[k]);
    });
    (children || []).forEach(function (c) { if (c) e.appendChild(c); });
    return e;
  }

  function thumb(src, alt) {
    return src ? el("img", { src: src, alt: alt, loading: "lazy", width: "396", height: "224" })
               : el("div", { "class": "ph", text: "+" });
  }

  var sheet = document.getElementById("sheet");
  function openSheet(item) {
    var img = document.getElementById("sheet-img");
    img.hidden = !item.image;
    if (item.image) { img.src = item.image; img.alt = item.title; }
    document.getElementById("sheet-title").textContent = item.title;
    document.getElementById("sheet-help").textContent = item.help;
    if (sheet.showModal) sheet.showModal();
  }
  document.getElementById("sheet-close").addEventListener("click", function () { sheet.close(); });
  sheet.addEventListener("click", function (e) { if (e.target === sheet) sheet.close(); });

  function card(item, tag) {
    var title = el("h3", { text: item.title }, [tag ? el("span", { "class": "tag", text: tag }) : null]);
    var b = el("button", { "class": "card", type: "button", "data-kind": item.kind },
      [thumb(item.image, item.title), el("div", { "class": "body" }, [title, el("p", { text: item.short })])]);
    b.addEventListener("click", function () { openSheet(item); });
    return b;
  }

  function shortHelp(s) {
    var i = s.indexOf(".");
    return i > 0 && i < 90 ? s.slice(0, i + 1) : s.slice(0, 90);
  }

  var games = document.getElementById("games");
  data.games.forEach(function (g) {
    var item = { title: g.name.fr, help: g.help.fr, short: shortHelp(g.help.fr), image: g.image,
                 kind: g.three_d ? "3d" : "2d" };
    games.appendChild(card(item, g.three_d ? "3D" : null));
  });

  var extras = document.getElementById("extras");
  data.courses.forEach(function (c) {
    var subj = c.subject === "physique" ? "physique-chimie" : "maths";
    extras.appendChild(card({ title: c.title, help: "Fiche de " + subj + " (" + c.level + "), lisible avec les flèches.",
      short: c.level + " · " + subj, image: c.image, kind: "course" }, c.level));
  });
  data.tools.forEach(function (t) {
    extras.appendChild(card({ title: t.name.fr, help: t.help, short: t.help, image: t.image, kind: "tool" }, null));
  });

  document.getElementById("n-games").textContent = data.games.length;
  document.getElementById("n-courses").textContent = data.courses.length;

  document.querySelectorAll(".chip").forEach(function (chip) {
    chip.addEventListener("click", function () {
      var f = chip.getAttribute("data-filter");
      document.querySelectorAll(".chip").forEach(function (c) { c.setAttribute("aria-pressed", String(c === chip)); });
      games.querySelectorAll(".card").forEach(function (c) {
        c.hidden = f !== "all" && c.getAttribute("data-kind") !== f;
      });
    });
  });
})();
