// PlusOS Studio : fabrication de PLUSOS.CFG et de LISEZMOI.txt.
// Mêmes règles que launcher/src/config.c (testées des deux côtés).
(function (root) {
  "use strict";

  var KEYS = ("UP DOWN LEFT RIGHT OK TAB_PREV TAB_NEXT PAGE_UP PAGE_DOWN SETTINGS CATALOG " +
    "TOOLS VARIABLE SHIFT ALPHA XOT FRAC SQRT POWER SQUARE EXPFUN COMMA SIN COS TAN " +
    "LEFTP RIGHTP 0 1 2 3 4 5 6 7 8 9 DOT EXP10 NEG PLUS MINUS MUL DIV").split(" ");
  var RESERVED = ["HOME", "AC", "BACK", "DEL", "EXE"];

  // Retourne { ok, keys, error } pour un code tapé par l'utilisateur.
  function checkSecret(text) {
    var words = text.toUpperCase().split(/[\s,]+/).filter(Boolean);
    if (!words.length) return { ok: true, keys: [] };          // code par défaut
    for (var i = 0; i < words.length; i++) {
      if (RESERVED.indexOf(words[i]) >= 0)
        return { ok: false, error: words[i] + " a déjà un rôle, choisis une autre touche." };
      if (KEYS.indexOf(words[i]) < 0)
        return { ok: false, error: "Touche inconnue : " + words[i] };
    }
    if (words.length < 4) return { ok: false, error: "Le code doit avoir au moins 4 touches." };
    if (words.length > 16) return { ok: false, error: "Le code a 16 touches au plus." };
    return { ok: true, keys: words };
  }

  // hidden : identifiants de sauvegarde des jeux à masquer ; secret : touches.
  function makeCfg(hidden, secret) {
    var lines = [
      "# PlusOS - configuration fabriquee par PlusOS Studio",
      "# A copier a la racine de la calculatrice, a cote de PlusOS_cw.g3a.",
      "",
    ];
    if (secret && secret.length) lines.push("secret = " + secret.join(" "));
    else lines.push("# secret = UP UP DOWN DOWN LEFT RIGHT LEFT RIGHT OK");
    if (hidden.length) lines.push("hide = " + hidden.join(" "));
    lines.push("");
    return lines.join("\r\n");
  }

  function makeReadme(opts) {
    var l = [
      "PlusOS " + opts.version + " - ton pack fabrique avec PlusOS Studio",
      "==========================================================",
      "",
    ];
    if (opts.g3a) {
      l.push(
        "PlusOS (add-in) pour Graph Math+ avec l'OS 02.00",
        "1. Installe MPM une fois (Windows) : voir https://www.planet-casio.com/",
        "   (cherche \"MPM\" ou \"Math Plus Mod\"). Ne mets plus l'OS a jour ensuite.",
        "2. Branche la calculatrice en USB, mode cle USB.",
        "3. Copie PlusOS_cw.g3a et PLUSOS.CFG a la racine.",
        "4. Ejecte proprement, puis HOME -> TOOLS -> PlusOS.",
        ""
      );
      if (opts.hiddenCount)
        l.push("Jeux masques par PLUSOS.CFG : " + opts.hiddenCount + ". Supprime la ligne",
          "\"hide =\" de PLUSOS.CFG pour tout revoir.", "");
    }
    if (opts.lite) {
      l.push(
        "PlusOS Lite (Python, sans MPM)",
        "Copie le dossier lite/ : tous ses fichiers .py a la racine de la calculatrice.",
        "Puis application Python -> plusos.py. Lance d'abord diag.py une fois.",
        ""
      );
    }
    l.push(
      "Mode examen : PlusOS ne fonctionne pas en mode examen et ne cherche jamais",
      "a le contourner. Logiciel libre (GPL-3.0), sans garantie."
    );
    return l.join("\r\n") + "\r\n";
  }

  var api = { checkSecret: checkSecret, makeCfg: makeCfg, makeReadme: makeReadme };
  if (typeof module !== "undefined" && module.exports) module.exports = api;
  else root.PlusCfg = api;
})(this);
