/*
 * NeurOne codebase tutorial: the page engine. Classic script (not a module) so the page works from file://.
 * Reads window.TUTORIAL_MODULES (questions.js) and window.TUTORIAL_DIAGRAMS / TUTORIAL_SIM (diagrams.js), which hold
 * keys, and window.TUTORIAL_LOCALES, which `bun scripts/sync-locales.ts --tutorial` generates from tutorial/locales/*.json into
 * the git-ignored tutorial/generated/locales.js.
 *
 * Every string a person reads is a key resolved here with t() / tPlural(), the rule of CLAUDE.md §17. The tutorial's
 * keys live in tutorial/locales/, not in the apps' locales/: the tutorial changes as the architecture does, it is not a
 * controlled document, and its text needs no legal or regulatory review (tutorial/README.md).
 * Progress is kept in localStorage only; nothing leaves the browser.
 */
(function () {
  "use strict";

  var MODULES = window.TUTORIAL_MODULES || [];
  var DIAGRAMS = window.TUTORIAL_DIAGRAMS || [];
  var SIM = window.TUTORIAL_SIM;
  var LOCALES = window.TUTORIAL_LOCALES;
  var STORE_KEY = "neurone-tutorial-v1";
  var THEME_KEY = "neurone-tutorial-theme";
  var LANG_KEY = "neurone-tutorial-lang";
  var SOURCE = "en";

  /* ── strings ───────────────────────────────────────────────────────────────── */
  /* The locale: ?lang= first, then the one picked before, then the browser's languages, then English. A browser tag
     matches a locale exactly, then by its language (fr-CA → fr, es-MX → es-419, zh-CN → zh-Hans). */
  function pickLocale() {
    if (!LOCALES) return SOURCE;
    var have = Object.keys(LOCALES);
    var asked = [];
    var q = /[?&]lang=([^&#]+)/.exec(location.search);
    if (q) asked.push(decodeURIComponent(q[1]));
    try { var saved = localStorage.getItem(LANG_KEY); if (saved) asked.push(saved); } catch (e) { }
    asked = asked.concat(navigator.languages || [navigator.language || SOURCE]);
    for (var i = 0; i < asked.length; i++) {
      var tag = asked[i], lang = tag.split("-")[0].toLowerCase();
      var exact = have.filter(function (h) { return h.toLowerCase() === tag.toLowerCase(); })[0];
      if (exact) return exact;
      var same = have.filter(function (h) { return h.split("-")[0].toLowerCase() === lang; });
      if (same.length) return same.indexOf(lang) >= 0 ? lang : same[0];
    }
    return SOURCE;
  }
  var LOCALE = pickLocale();
  var STRINGS = (LOCALES && LOCALES[LOCALE]) || {};
  var FALLBACK = (LOCALES && LOCALES[SOURCE]) || {};
  /* A key missing from a locale falls back to English, then to the key itself, so a gap shows rather than hides. */
  function t(key, args) {
    var s = STRINGS[key] !== undefined ? STRINGS[key] : (FALLBACK[key] !== undefined ? FALLBACK[key] : key);
    return args ? s.replace(/\{(\d+)\}/g, function (m, n) { return args[n] !== undefined ? String(args[n]) : m; }) : s;
  }
  /* Plural families end in _ZERO.._OTHER; the category comes from the locale's CLDR rules, as on the apps (§17.2). */
  function tPlural(base, n, args) {
    var cat = (typeof Intl !== "undefined" && Intl.PluralRules) ? new Intl.PluralRules(LOCALE).select(n).toUpperCase() : (n === 1 ? "ONE" : "OTHER");
    var key = (n === 0 && FALLBACK[base + "_ZERO"] !== undefined) ? base + "_ZERO" : base + "_" + cat;
    if (STRINGS[key] === undefined && FALLBACK[key] === undefined) key = base + "_OTHER";
    return t(key, args || [n]);
  }
  /* A translated template whose arguments are already HTML: escape and mark up the template, then insert them. */
  function tHtml(key, htmlArgs) {
    return fmt(t(key)).replace(/\{(\d+)\}/g, function (m, n) { return htmlArgs[n] !== undefined ? htmlArgs[n] : m; });
  }
  /* Data tables hold keys; a bare repository path in a cite or file list is an identifier and stays as it is. */
  function tx(v) { return /^[A-Z][A-Z0-9_]*$/.test(v) ? t(v) : v; }

  /* ── progress store ────────────────────────────────────────────────────────── */
  var progress = load();
  function load() {
    try { return JSON.parse(localStorage.getItem(STORE_KEY)) || { q: {} }; } catch (e) { return { q: {} }; }
  }
  function save() {
    try { localStorage.setItem(STORE_KEY, JSON.stringify(progress)); } catch (e) { /* private mode: progress is session-only */ }
    refreshScores();
  }
  function record(qid, value) { progress.q[qid] = value; save(); }

  /* ── helpers ───────────────────────────────────────────────────────────────── */
  function esc(s) {
    return String(s).replace(/&/g, "&amp;").replace(/</g, "&lt;").replace(/>/g, "&gt;").replace(/"/g, "&quot;");
  }
  /* Plain text with `code`, **bold** and *italic*: escape first, then mark up, so nothing in the data is ever HTML.
     Code spans are cut out first, so an asterisk inside one (`np_*_NNN.md`) is never read as emphasis. */
  function fmt(s) {
    return esc(s).split(/(`[^`]+`)/).map(function (part) {
      if (part.length > 1 && part.charAt(0) === "`" && part.charAt(part.length - 1) === "`") return "<code>" + part.slice(1, -1) + "</code>";
      return part.replace(/\*\*([^*]+)\*\*/g, "<strong>$1</strong>")
        .replace(/(^|[^\w*])\*([^*\s](?:[^*]*[^*\s])?)\*(?![\w*])/g, "$1<em>$2</em>");
    }).join("");
  }
  function el(tag, attrs, html) {
    var n = document.createElement(tag);
    if (attrs) for (var k in attrs) { if (attrs[k] !== null && attrs[k] !== undefined) n.setAttribute(k, attrs[k]); }
    if (html !== undefined) n.innerHTML = html;
    return n;
  }
  function shuffle(a, seed) {
    /* deterministic per question, so a reload shows the same scramble */
    var r = a.slice(), s = 0;
    for (var i = 0; i < seed.length; i++) s = (s * 31 + seed.charCodeAt(i)) >>> 0;
    for (var j = r.length - 1; j > 0; j--) {
      s = (s * 1103515245 + 12345) >>> 0;
      var k = s % (j + 1), t = r[j]; r[j] = r[k]; r[k] = t;
    }
    /* never present an order question already solved */
    if (r.every(function (v, i) { return v === i; }) && r.length > 1) { var t2 = r[0]; r[0] = r[1]; r[1] = t2; }
    return r;
  }
  function sameSet(a, b) {
    if (a.length !== b.length) return false;
    var x = a.slice().sort(), y = b.slice().sort();
    return x.every(function (v, i) { return v === y[i]; });
  }
  var TYPE_LABEL = { single: "TYPE_SINGLE", multi: "TYPE_MULTI", order: "TYPE_ORDER", walk: "TYPE_WALK" };

  /* ── scoring ───────────────────────────────────────────────────────────────── */
  function moduleScore(m) {
    var done = 0, right = 0;
    m.questions.forEach(function (q) {
      var p = progress.q[q.id];
      if (p && p.done) { done++; if (p.correct) right++; }
    });
    return { done: done, right: right, total: m.questions.length };
  }
  function totals() {
    var t = { done: 0, right: 0, total: 0 };
    MODULES.forEach(function (m) { var s = moduleScore(m); t.done += s.done; t.right += s.right; t.total += s.total; });
    return t;
  }
  function refreshScores() {
    var sum = totals();
    var meter = document.querySelector(".top .meter > span");
    if (meter) meter.style.width = (sum.total ? (100 * sum.done / sum.total) : 0) + "%";
    var sc = document.querySelector(".top .score");
    if (sc) sc.textContent = t("SCORE_TOTAL", [sum.right, sum.done, sum.total]);
    MODULES.forEach(function (m) {
      var a = document.querySelector('nav.side a[data-id="' + m.id + '"]');
      var b = a && a.querySelector(".badge");
      if (b) { var s = moduleScore(m); b.textContent = s.right + "/" + s.total; }
    });
    var ms = document.querySelector(".modscore");
    if (ms && ms.dataset.mod) {
      var mm = MODULES.filter(function (x) { return x.id === ms.dataset.mod; })[0];
      if (mm) { var s2 = moduleScore(mm); ms.querySelector("span").textContent = t("SCORE_MODULE", [s2.right, s2.total, s2.done]); }
    }
  }

  /* ── question renderers ────────────────────────────────────────────────────── */
  function renderQuestion(q, num) {
    var card = el("section", { "class": "card q", id: "q-" + q.id, "aria-labelledby": "qp-" + q.id });
    card.appendChild(el("div", { "class": "qhead" },
      "<span class=\"qtype\">" + esc(TYPE_LABEL[q.type] ? t(TYPE_LABEL[q.type]) : q.type) + "</span><span class=\"qtype\">" + esc(t("QUESTION_NUMBER", [num])) + "</span>"));
    card.appendChild(el("p", { "class": "prompt", id: "qp-" + q.id }, fmt(t(q.prompt))));
    if (q.code) card.appendChild(el("pre", null, "<code>" + esc(t(q.code)) + "</code>"));
    var body = el("div");
    card.appendChild(body);
    if (q.type === "order") renderOrder(q, body);
    else if (q.type === "walk") renderWalk(q, body);
    else renderChoice(q, body, q.id, q, function (res) { record(q.id, { done: true, correct: res.correct, chosen: res.chosen }); });
    return card;
  }

  /* single / multi. `spec` has options/answer/explain; `onGraded(res)` records it; `prior` restores a graded state. */
  function renderChoice(q, host, key, spec, onGraded, prior, afterGrade) {
    host.innerHTML = "";
    var multi = Array.isArray(spec.answer);
    var chosen = [];
    var opts = el("div", { "class": "opts", role: "group", "aria-label": t("OPTIONS_LABEL") });
    var buttons = spec.options.map(function (key, i) {
      var b = el("button", { type: "button", "class": "opt" + (multi ? " multi" : ""), "aria-pressed": "false" },
        "<span class=\"mark\" aria-hidden=\"true\"></span><span>" + fmt(t(key)) + "</span>");
      b.addEventListener("click", function () {
        if (multi) {
          var at = chosen.indexOf(i);
          if (at >= 0) chosen.splice(at, 1); else chosen.push(i);
        } else { chosen = [i]; }
        buttons.forEach(function (bb, j) { bb.setAttribute("aria-pressed", chosen.indexOf(j) >= 0 ? "true" : "false"); });
        check.disabled = chosen.length === 0;
      });
      opts.appendChild(b);
      return b;
    });
    host.appendChild(opts);
    var actions = el("div", { "class": "actions" });
    var check = el("button", { type: "button", "class": "btn", disabled: "disabled" }, esc(t("CHECK_ANSWER")));
    var verdict = el("span", { "class": "verdict", role: "status", "aria-live": "polite" });
    actions.appendChild(check); actions.appendChild(verdict);
    host.appendChild(actions);
    var explainHost = el("div");
    host.appendChild(explainHost);

    function grade(sel, fromStore) {
      var right = multi ? spec.answer : [spec.answer];
      var correct = sameSet(sel, right);
      buttons.forEach(function (b, i) {
        b.disabled = true;
        b.setAttribute("aria-pressed", sel.indexOf(i) >= 0 ? "true" : "false");
        if (right.indexOf(i) >= 0) b.classList.add(sel.indexOf(i) >= 0 ? "correct" : "missed");
        else if (sel.indexOf(i) >= 0) b.classList.add("wrong");
      });
      check.remove();
      verdict.className = "verdict " + (correct ? "ok" : "bad");
      verdict.textContent = t(correct ? "VERDICT_CORRECT" : (multi ? "VERDICT_MISSED" : "VERDICT_WRONG"));
      explainHost.appendChild(explainBox(t(spec.explain), spec.cite || q.cite));
      if (!fromStore) {
        var retry = el("button", { type: "button", "class": "btn ghost" }, esc(t("TRY_AGAIN")));
        retry.addEventListener("click", function () { renderChoice(q, host, key, spec, onGraded, null, afterGrade); });
        actions.appendChild(retry);
        onGraded({ correct: correct, chosen: sel });
      } else {
        var retry2 = el("button", { type: "button", "class": "btn ghost" }, esc(t("TRY_AGAIN")));
        retry2.addEventListener("click", function () { renderChoice(q, host, key, spec, onGraded, null, afterGrade); });
        actions.appendChild(retry2);
      }
      if (afterGrade) afterGrade(correct, actions);
    }
    check.addEventListener("click", function () { grade(chosen.slice(), false); });
    var p = prior !== undefined ? prior : progress.q[key];
    if (p && p.done && p.chosen) grade(p.chosen, true);
  }

  function explainBox(text, cite) {
    var box = el("div", { "class": "explain" }, fmt(text));
    if (cite && cite.length) box.appendChild(el("div", { "class": "cite" }, tHtml("READ_CITES", [cite.map(function (c) { return fmt(tx(c)); }).join(" · ")])));
    return box;
  }

  function renderOrder(q, host) {
    host.innerHTML = "";
    var p = progress.q[q.id];
    var order = (p && p.done && p.order) ? p.order.slice() : shuffle(q.options.map(function (_, i) { return i; }), q.id);
    var list = el("ol", { "class": "order-list", "aria-label": t("ORDER_LIST_LABEL") });
    host.appendChild(list);
    var actions = el("div", { "class": "actions" });
    var check = el("button", { type: "button", "class": "btn" }, esc(t("CHECK_ORDER")));
    var verdict = el("span", { "class": "verdict", role: "status", "aria-live": "polite" });
    actions.appendChild(check); actions.appendChild(verdict);
    host.appendChild(actions);
    var explainHost = el("div");
    host.appendChild(explainHost);
    var locked = false;

    function draw(focusIdx, focusDir) {
      list.innerHTML = "";
      order.forEach(function (optIdx, pos) {
        var li = el("li");
        li.appendChild(el("span", { "class": "pos" }, String(pos + 1) + "."));
        li.appendChild(el("span", { "class": "txt" }, fmt(t(q.options[optIdx]))));
        if (!locked) {
          var mv = el("span", { "class": "mv" });
          var up = el("button", { type: "button", "aria-label": t("MOVE_UP", [pos + 1]) }, "▲");
          var dn = el("button", { type: "button", "aria-label": t("MOVE_DOWN", [pos + 1]) }, "▼");
          up.disabled = pos === 0; dn.disabled = pos === order.length - 1;
          up.addEventListener("click", function () { swap(pos, pos - 1); draw(pos - 1, "up"); });
          dn.addEventListener("click", function () { swap(pos, pos + 1); draw(pos + 1, "down"); });
          mv.appendChild(up); mv.appendChild(dn); li.appendChild(mv);
        } else {
          li.classList.add(optIdx === pos ? "correct" : "wrong");
        }
        list.appendChild(li);
      });
      if (focusIdx !== undefined) {
        var btns = list.children[focusIdx] && list.children[focusIdx].querySelectorAll(".mv button");
        if (btns && btns.length) { var b = focusDir === "up" ? btns[0] : btns[1]; (b.disabled ? (btns[0].disabled ? btns[1] : btns[0]) : b).focus(); }
      }
    }
    function swap(a, b) { var t = order[a]; order[a] = order[b]; order[b] = t; }
    function grade(fromStore) {
      locked = true;
      var correct = order.every(function (v, i) { return v === i; });
      draw();
      check.remove();
      verdict.className = "verdict " + (correct ? "ok" : "bad");
      verdict.textContent = t(correct ? "CORRECT_ORDER" : "VERDICT_ORDER_WRONG");
      if (!correct) {
        var ol = "<p><strong>" + esc(t("CORRECT_ORDER")) + "</strong></p><ol>" + q.options.map(function (o) { return "<li>" + fmt(t(o)) + "</li>"; }).join("") + "</ol>";
        explainHost.appendChild(el("div", { "class": "explain" }, ol));
      }
      explainHost.appendChild(explainBox(t(q.explain), q.cite));
      var retry = el("button", { type: "button", "class": "btn ghost" }, esc(t("TRY_AGAIN")));
      retry.addEventListener("click", function () { delete progress.q[q.id]; save(); renderOrder(q, host); });
      actions.appendChild(retry);
      if (!fromStore) record(q.id, { done: true, correct: correct, order: order.slice() });
    }
    check.addEventListener("click", function () { grade(false); });
    draw();
    if (p && p.done) grade(true);
  }

  function renderWalk(q, host) {
    host.innerHTML = "";
    var p = progress.q[q.id];
    var state = (p && p.steps) ? p : { steps: [], done: false, correct: false };
    var pills = el("div", { "class": "steps", "aria-label": t("STEPS_LABEL") });
    host.appendChild(pills);
    var stage = el("div");
    host.appendChild(stage);

    function drawPills(cur) {
      pills.innerHTML = "";
      q.steps.forEach(function (_, i) {
        var s = state.steps[i];
        var cls = s ? (s.correct ? "ok" : "bad") : (i === cur ? "cur" : "");
        pills.appendChild(el("span", { "class": cls }, esc(t("STEP_PILL", [i + 1]))));
      });
    }
    function show(i) {
      drawPills(i);
      stage.innerHTML = "";
      if (i >= q.steps.length) { finish(); return; }
      var step = q.steps[i];
      stage.appendChild(el("p", { "class": "prompt" }, tHtml("STEP_OF", [i + 1, q.steps.length, fmt(t(step.prompt))])));
      if (step.code) stage.appendChild(el("pre", null, "<code>" + esc(t(step.code)) + "</code>"));
      var inner = el("div");
      stage.appendChild(inner);
      var stepKey = q.id + "#" + i;
      var priorStep = state.steps[i] ? { done: true, chosen: state.steps[i].chosen } : null;
      renderChoice(q, inner, stepKey, { options: step.options, answer: step.answer, explain: step.explain, cite: [] },
        function (res) {
          /* first attempt counts; a retry after a wrong answer still lets you continue */
          if (!state.steps[i]) state.steps[i] = { correct: res.correct, chosen: res.chosen };
          persist(false);
          drawPills(i);
        }, priorStep,
        function (correct, actions) {
          var next = el("button", { type: "button", "class": "btn" }, esc(t(i + 1 < q.steps.length ? "NEXT_STEP" : "FINISH_WALK")));
          next.addEventListener("click", function () { show(i + 1); var h = stage.querySelector(".prompt"); if (h) h.setAttribute("tabindex", "-1"), h.focus(); });
          actions.appendChild(next);
        });
    }
    function persist(done) {
      state.done = done || state.done;
      state.correct = q.steps.every(function (_, i) { return state.steps[i] && state.steps[i].correct; });
      record(q.id, { done: state.done, correct: state.correct, steps: state.steps });
    }
    function finish() {
      persist(true);
      var right = state.steps.filter(function (s) { return s && s.correct; }).length;
      stage.appendChild(el("p", { "class": "verdict " + (right === q.steps.length ? "ok" : "bad") },
        esc(t("WALK_DONE", [right, q.steps.length]))));
      if (q.cite) stage.appendChild(explainBox(t("WALK_SOURCES"), q.cite));
      var again = el("button", { type: "button", "class": "btn ghost" }, esc(t("RESTART_WALK")));
      again.addEventListener("click", function () { delete progress.q[q.id]; save(); renderWalk(q, host); });
      stage.appendChild(again);
    }
    var firstOpen = 0;
    while (firstOpen < q.steps.length && state.steps[firstOpen]) firstOpen++;
    show(state.done ? q.steps.length : firstOpen);
  }

  /* ── diagrams ──────────────────────────────────────────────────────────────── */
  var SVGNS = "http://www.w3.org/2000/svg";
  function svg(tag, attrs) {
    var n = document.createElementNS(SVGNS, tag);
    for (var k in attrs) n.setAttribute(k, attrs[k]);
    return n;
  }
  function edgePoints(a, b) {
    var ax = a.x + a.w / 2, ay = a.y + a.h / 2, bx = b.x + b.w / 2, by = b.y + b.h / 2;
    function clip(n, cx, cy, tx, ty) {
      var dx = tx - cx, dy = ty - cy;
      if (dx === 0 && dy === 0) return [cx, cy];
      var sx = dx === 0 ? Infinity : (n.w / 2) / Math.abs(dx), sy = dy === 0 ? Infinity : (n.h / 2) / Math.abs(dy);
      var s = Math.min(sx, sy);
      return [cx + dx * s, cy + dy * s];
    }
    return [clip(a, ax, ay, bx, by), clip(b, bx, by, ax, ay)];
  }
  function renderDiagram(d, host) {
    var wrap = el("div", { "class": "diagram" });
    var s = svg("svg", { viewBox: "0 0 " + d.width + " " + d.height, role: "img", "aria-label": t(d.title) });
    var defs = svg("defs", {});
    var mk = svg("marker", { id: "arrow-" + d.id, viewBox: "0 0 10 10", refX: "9", refY: "5", markerWidth: "7", markerHeight: "7", orient: "auto-start-reverse" });
    mk.appendChild(svg("path", { d: "M0,0 L10,5 L0,10 z" }));
    defs.appendChild(mk); s.appendChild(defs);
    var byId = {};
    d.nodes.forEach(function (n) { byId[n.id] = n; });
    var edgeEls = {}, nodeEls = {};
    d.edges.forEach(function (e) {
      var a = byId[e[0]], b = byId[e[1]];
      var pts = edgePoints(a, b);
      var g = svg("g", { "class": "edge" });
      g.appendChild(svg("path", { d: "M" + pts[0][0] + "," + pts[0][1] + " L" + pts[1][0] + "," + pts[1][1], "marker-end": "url(#arrow-" + d.id + ")" }));
      if (e[2]) {
        var label = t(e[2]);
        var len = Math.hypot(pts[1][0] - pts[0][0], pts[1][1] - pts[0][1]);
        var tip = svg("title", {}); tip.textContent = label; g.appendChild(tip);
        /* a label wider than its edge would sit under the boxes: those edges keep the label as a tooltip only */
        if (len >= label.length * 7.5 + 30) {
          var txt = svg("text", { x: (pts[0][0] + pts[1][0]) / 2 + 4, y: (pts[0][1] + pts[1][1]) / 2 - 5 });
          txt.textContent = label; g.appendChild(txt);
        }
      }
      s.appendChild(g);
      edgeEls[e[0] + ">" + e[1]] = g;
    });
    d.nodes.forEach(function (n) {
      var g = svg("g", { "class": "node", tabindex: "0", role: "button", "aria-label": t(n.label) + ": " + t(n.sub) });
      g.appendChild(svg("rect", { x: n.x, y: n.y, width: n.w, height: n.h }));
      var t1 = svg("text", { x: n.x + n.w / 2, y: n.y + n.h / 2 - 4, "text-anchor": "middle" }); t1.textContent = t(n.label);
      var t2 = svg("text", { x: n.x + n.w / 2, y: n.y + n.h / 2 + 15, "text-anchor": "middle", "class": "sub" }); t2.textContent = t(n.sub);
      g.appendChild(t1); g.appendChild(t2);
      g.addEventListener("click", function () { select(n.id); });
      g.addEventListener("keydown", function (ev) { if (ev.key === "Enter" || ev.key === " ") { ev.preventDefault(); select(n.id); } });
      s.appendChild(g);
      nodeEls[n.id] = g;
    });
    wrap.appendChild(s);

    var ctl = el("div", { "class": "dctl" });
    var prev = el("button", { type: "button", "class": "btn ghost" }, esc(t("DIAG_BACK")));
    var play = el("button", { type: "button", "class": "btn" }, esc(t("DIAG_PLAY")));
    var next = el("button", { type: "button", "class": "btn ghost" }, esc(t("DIAG_STEP")));
    var reset = el("button", { type: "button", "class": "btn ghost" }, esc(t("DIAG_RESET")));
    var counter = el("span", { "class": "qtype" });
    [prev, play, next, reset, counter].forEach(function (b) { ctl.appendChild(b); });
    wrap.appendChild(ctl);
    var caption = el("div", { "class": "caption", role: "status", "aria-live": "polite" }, fmt(t("DIAG_HINT")));
    wrap.appendChild(caption);
    var detail = el("div", { "class": "card detail" }, "<p class=\"lede\">" + fmt(t("DIAG_DETAIL_HINT")) + "</p>");
    wrap.appendChild(detail);
    host.appendChild(wrap);
    /* A label wider than its box (a long translation) shrinks until it fits; the box keeps its size. Measured after
       insertion, since text has no length before it is laid out. */
    Array.prototype.forEach.call(s.querySelectorAll("g.node"), function (g) {
      var room = g.querySelector("rect").width.baseVal.value - 8;
      Array.prototype.forEach.call(g.querySelectorAll("text"), function (tx) {
        for (var i = 0, w; i < 3 && (w = tx.getComputedTextLength()) > room; i++) {   /* glyphs do not scale exactly linearly */
          tx.style.fontSize = (parseFloat(getComputedStyle(tx).fontSize) * 0.98 * room / w).toFixed(2) + "px";
        }
      });
    });

    var cur = -1, timer = null;
    function paint() {
      Object.keys(nodeEls).forEach(function (k) { nodeEls[k].classList.remove("on"); });
      Object.keys(edgeEls).forEach(function (k) { edgeEls[k].classList.remove("on"); });
      if (cur >= 0) {
        var st = d.steps[cur];
        st.on.forEach(function (id) { if (nodeEls[id]) nodeEls[id].classList.add("on"); if (edgeEls[id]) edgeEls[id].classList.add("on"); });
        caption.innerHTML = "<strong>" + (cur + 1) + ".</strong> " + fmt(t(st.say));
        counter.textContent = t("DIAG_COUNTER", [cur + 1, d.steps.length]);
      } else { counter.textContent = ""; }
      prev.disabled = cur <= 0; next.disabled = cur >= d.steps.length - 1;
    }
    function go(i) { cur = Math.max(0, Math.min(d.steps.length - 1, i)); paint(); }
    function stop() { if (timer) { clearInterval(timer); timer = null; } play.textContent = t("DIAG_PLAY"); }
    prev.addEventListener("click", function () { stop(); go(cur - 1); });
    next.addEventListener("click", function () { stop(); go(cur + 1); });
    reset.addEventListener("click", function () { stop(); cur = -1; paint(); caption.innerHTML = fmt(t("DIAG_RESET_DONE")); });
    play.addEventListener("click", function () {
      if (timer) { stop(); return; }
      if (cur >= d.steps.length - 1) cur = -1;
      go(cur + 1);
      play.textContent = t("DIAG_PAUSE");
      timer = setInterval(function () { if (cur >= d.steps.length - 1) { stop(); return; } go(cur + 1); }, 2600);
    });
    function select(id) {
      var n = byId[id];
      Object.keys(nodeEls).forEach(function (k) { nodeEls[k].classList.toggle("sel", k === id); });
      detail.innerHTML = "<h4>" + esc(t(n.label)) + " <span class=\"qtype\">" + esc(t(n.sub)) + "</span></h4><p>" + fmt(t(n.detail)) + "</p>" +
        "<div class=\"qtype\">" + esc(t("DIAG_FILES")) + "</div><ul class=\"files\">" + n.files.map(function (f) { return "<li>" + fmt("`" + tx(f) + "`") + "</li>"; }).join("") + "</ul>";
    }
    paint();
    return { stop: stop };
  }

  /* ── safety-gate simulator (teaching model of np_safety_main.c) ───────────── */
  function renderSim(host) {
    var box = el("div", { "class": "card" });
    box.appendChild(el("h3", { "class": "flush" }, esc(t("SIM_TITLE"))));
    box.appendChild(el("p", { "class": "lede" }, fmt(t("SIM_LEDE"))));
    var grid = el("div", { "class": "sim" });
    var left = el("div"), right = el("div");
    grid.appendChild(left); grid.appendChild(right); box.appendChild(grid);
    host.appendChild(box);

    var req = { PBM_CRANIAL: true, TDCS: true, VNS_HRV: true, VISUAL: true, CVNS: true };
    var cond = {};
    SIM.conditions.forEach(function (c) { cond[c.id] = c.def; });

    var fsCh = el("fieldset"); fsCh.appendChild(el("legend", null, esc(t("SIM_REQUESTED"))));
    SIM.channels.forEach(function (ch) {
      var id = "simch-" + ch.id;
      var lab = el("label", { "for": id });
      var cb = el("input", { type: "checkbox", id: id });
      cb.checked = !!req[ch.id];
      cb.addEventListener("change", function () { req[ch.id] = cb.checked; run(); });
      lab.appendChild(cb); lab.appendChild(document.createTextNode(t(ch.label)));
      fsCh.appendChild(lab);
    });
    var fsCo = el("fieldset"); fsCo.appendChild(el("legend", null, esc(t("SIM_CONDITIONS"))));
    SIM.conditions.forEach(function (c) {
      var id = "simco-" + c.id;
      if (c.kind === "select") {
        var lab = el("label", { "for": id, "class": "stack" }, esc(t(c.label)));
        var sel = el("select", { id: id });
        c.options.forEach(function (o) { var opt = el("option", { value: o[0] }, esc(t(o[1]))); if (o[0] === c.def) opt.selected = true; sel.appendChild(opt); });
        sel.addEventListener("change", function () { cond[c.id] = sel.value; run(); });
        lab.appendChild(sel); fsCo.appendChild(lab);
      } else {
        var lab2 = el("label", { "for": id });
        var cb = el("input", { type: "checkbox", id: id });
        cb.checked = !!c.def;
        cb.addEventListener("change", function () { cond[c.id] = cb.checked; run(); });
        lab2.appendChild(cb); lab2.appendChild(document.createTextNode(t(c.label)));
        fsCo.appendChild(lab2);
      }
    });
    left.appendChild(fsCh); left.appendChild(fsCo);
    var out = el("div", { "aria-live": "polite" });
    right.appendChild(out);

    function names(set) { return set.length ? set.map(function (id) { return t(SIM.channels.filter(function (c) { return c.id === id; })[0].label); }).join(", ") : t("SIM_NONE"); }
    /* " Withheld: …." after a sentence, only when something was cut */
    function withheld(set) { return set.length ? " " + t("SIM_WITHHELD", [names(set)]) : ""; }
    function run() {
      var trace = [], status = [];
      var requested = SIM.channels.filter(function (c) { return req[c.id]; }).map(function (c) { return c.id; });
      var g = [];
      function remove(pred, fn, why) {
        var cut = g.filter(pred);
        g = g.filter(function (id) { return cut.indexOf(id) < 0; });
        trace.push({ fn: fn, cls: cut.length ? "cut" : "", text: cut.length ? t(why) + withheld(cut) : t("SIM_NO_CHANGE") });
      }
      function ch(id) { return SIM.channels.filter(function (c) { return c.id === id; })[0]; }

      /* status bits the grant reads */
      if (cond.sig === "bad") status.push("FAULT", "CUTOFF");
      if (cond.sig === "pending") status.push("SIG_PENDING");
      if (cond.tick) status.push("FAULT", "CUTOFF");
      if (cond.thermal) status.push("THERMAL", "CUTOFF");
      if (cond.charge) status.push("CHARGE", "CUTOFF");
      if (cond.cardiac) status.push("CARDIAC", "CUTOFF");
      var allFault = cond.sig !== "ok" || cond.tick || cond.thermal || cond.charge;

      if (cond.beat === "live") {
        if (allFault) {
          g = [];
          trace.push({ fn: "np_spi_watchdog_tick()", cls: "cut", text: t("SIM_ALL_FAULT") });
        } else {
          g = requested.slice();
          var cardiacCut = cond.cardiac ? g.filter(function (id) { return ch(id).cardiac; }) : [];
          g = g.filter(function (id) { return cardiacCut.indexOf(id) < 0; });
          trace.push({ fn: "np_spi_watchdog_tick()", cls: "grant", text: t("SIM_GRANT", [names(requested)]) + (cardiacCut.length ? " " + t("SIM_CARDIAC_ONLY", [names(cardiacCut)]) : "") });
        }
      } else {
        g = requested.slice();
        trace.push({ fn: "np_spi_watchdog_tick()", cls: "", text: t(cond.beat === "replay" ? "SIM_REPLAY" : "SIM_NO_BEAT") + " " + t("SIM_LAST_GRANT") });
      }
      if (cond.beat !== "live") {
        status.push("WATCHDOG", "CUTOFF");
        var before = g.slice(); g = [];
        trace.push({ fn: "np_spi_watchdog_check()", cls: before.length ? "cut" : "", text: t("SIM_WD_EXPIRED", [names(before)]) });
      } else trace.push({ fn: "np_spi_watchdog_check()", cls: "", text: t("SIM_WD_FRESH") });

      if (cond.tick) { var b2 = g.slice(); g = []; trace.push({ fn: "np_spi_watchdog_tick_liveness()", cls: b2.length ? "cut" : "", text: t("SIM_TICK_FAULT") + withheld(b2) }); }
      else trace.push({ fn: "np_spi_watchdog_tick_liveness()", cls: "", text: t("SIM_TICK_OK") });

      if (cond.thermal) {
        var bt = g.slice(); g = [];
        trace.push({ fn: "np_thermal_interlock_tick()", cls: "cut", text: t("SIM_THERMAL_TRIP") + withheld(bt) });
      } else trace.push({ fn: "np_thermal_interlock_tick()", cls: "", text: t("SIM_THERMAL_OK") });
      remove(function (id) { return cond.cardiac && ch(id).cardiac; }, "np_cardiac_interlock_tick()", "SIM_WHY_CARDIAC");
      remove(function (id) { return cond.geomLost && ch(id).geom; }, "np_charge_monitor_geom_gate()", "SIM_WHY_GEOM");
      remove(function (id) { return cond.undeclared && ch(id).electrical; }, "np_charge_monitor_decl_gate()", "SIM_WHY_DECL");
      remove(function (id) { return cond.impFail && ch(id).imp; }, "np_impedance_check_gate()", "SIM_WHY_IMP");
      remove(function (id) { return !cond.t2 && ch(id).t2; }, "np_tier_identity_gate()", "SIM_WHY_TIER");
      if (cond.charge) {
        var bc = g.slice(); g = [];
        trace.push({ fn: "np_charge_monitor_tick()", cls: "cut", text: t("SIM_CHARGE_TRIP") + withheld(bc) });
      } else trace.push({ fn: "np_charge_monitor_tick()", cls: "", text: t("SIM_CHARGE_OK") });
      trace.push({ fn: "np_gpio_mgr_apply()", cls: g.length ? "grant" : "cut", text: g.length ? t("SIM_APPLY_ON", [names(g)]) : t("SIM_APPLY_OFF") });

      var uniq = status.filter(function (s, i) { return status.indexOf(s) === i; });
      out.innerHTML = "";
      var ol = el("ol", { "class": "trace" });
      trace.forEach(function (t) { ol.appendChild(el("li", { "class": t.cls }, "<div class=\"fn\">" + esc(t.fn) + "</div>" + fmt(t.text))); });
      out.appendChild(ol);
      out.appendChild(el("div", { "class": "statusbits" }, esc(t("SIM_STATUS", [uniq.length ? uniq.join(" | ") : "OK"]))));
      var lines = el("div", { "class": "lines" });
      SIM.channels.forEach(function (c) {
        var on = g.indexOf(c.id) >= 0;
        lines.appendChild(el("div", { "class": "line " + (on ? "on" : "off") }, esc(t(on ? "SIM_LINE_ON" : "SIM_LINE_OFF", [t(c.label)]))));
      });
      out.appendChild(lines);
    }
    run();
  }

  /* ── pages ─────────────────────────────────────────────────────────────────── */
  /* folder, tracked files, description key */
  var REPO = [
    ["firmware/", 666, "REPO_FIRMWARE"], ["common/", 518, "REPO_COMMON"], ["app/", 372, "REPO_APP"], ["docs/", 446, "REPO_DOCS"],
    ["protocols/", 77, "REPO_PROTOCOLS"], ["scripts/", 87, "REPO_SCRIPTS"], ["editscripts/", 51, "REPO_EDITSCRIPTS"], ["npps/", 37, "REPO_NPPS"],
    ["simulator/", 71, "REPO_SIMULATOR"], ["ci/", 33, "REPO_CI"], [".github/", 26, "REPO_GITHUB"], ["infra/", 89, "REPO_INFRA"],
    ["locales/", 12, "REPO_LOCALES"], ["cad/", 7, "REPO_CAD"], ["tutorial/", 17, "REPO_TUTORIAL"], ["hardware/", 80, "REPO_HARDWARE"]
  ];
  /* term key, definition key */
  var GLOSSARY = [
    ["GLOSS_UHDR_TERM", "GLOSS_UHDR_DEF"], ["GLOSS_SHDR_TERM", "GLOSS_SHDR_DEF"], ["GLOSS_HDR_TERM", "GLOSS_HDR_DEF"],
    ["GLOSS_TIERS_TERM", "GLOSS_TIERS_DEF"], ["GLOSS_SAFETY_MCU_TERM", "GLOSS_SAFETY_MCU_DEF"], ["GLOSS_HUB_TERM", "GLOSS_HUB_DEF"],
    ["GLOSS_NPPS_TERM", "GLOSS_NPPS_DEF"], ["GLOSS_DESCRIPTOR_TERM", "GLOSS_DESCRIPTOR_DEF"], ["GLOSS_OI_TERM", "GLOSS_OI_DEF"],
    ["GLOSS_REQ_TERM", "GLOSS_REQ_DEF"], ["GLOSS_UC_TERM", "GLOSS_UC_DEF"], ["GLOSS_DHF_TERM", "GLOSS_DHF_DEF"],
    ["GLOSS_FRAGMENT_TERM", "GLOSS_FRAGMENT_DEF"], ["GLOSS_PRINCIPAL_TERM", "GLOSS_PRINCIPAL_DEF"], ["GLOSS_LAYERS_TERM", "GLOSS_LAYERS_DEF"],
    ["GLOSS_WARRANTY_TERM", "GLOSS_WARRANTY_DEF"], ["GLOSS_REFUSE_TERM", "GLOSS_REFUSE_DEF"], ["GLOSS_FIXED_SHAPE_TERM", "GLOSS_FIXED_SHAPE_DEF"],
    ["GLOSS_SOUP_TERM", "GLOSS_SOUP_DEF"], ["GLOSS_GATE_TERM", "GLOSS_GATE_DEF"]
  ];
  function list(keys, cls) {
    return "<ol" + (cls ? " class=\"" + cls + "\"" : "") + ">" + keys.map(function (k) { return "<li>" + fmt(t(k)) + "</li>"; }).join("") + "</ol>";
  }

  function pageStart(main) {
    main.appendChild(el("h2", null, esc(t("START_TITLE"))));
    main.appendChild(el("p", { "class": "lede" }, fmt(t("START_LEDE"))));
    var why = el("div", { "class": "card why" });
    why.innerHTML = "<h4>" + esc(t("WHY_HEADING")) + "</h4><p>" + fmt(t("START_WHY")) + "</p>";
    main.appendChild(why);
    main.appendChild(el("h3", null, esc(t("START_CONSTRAINTS_HEADING"))));
    var c = el("div", { "class": "card" });
    c.innerHTML = list(["START_CONSTRAINT_1", "START_CONSTRAINT_2", "START_CONSTRAINT_3"]);
    main.appendChild(c);
    main.appendChild(el("h3", null, esc(t("START_HOW_HEADING"))));
    var how = el("div", { "class": "card" });
    how.innerHTML = list(["START_HOW_1", "START_HOW_2", "START_HOW_3", "START_HOW_4"]);
    main.appendChild(how);
    main.appendChild(el("h3", null, esc(t("START_REPO_HEADING"))));
    var grid = el("div", { "class": "grid" });
    REPO.forEach(function (r) {
      var tile = el("button", { type: "button", "class": "tile", "aria-expanded": "false" },
        "<span class=\"n\">" + esc(tPlural("REPO_FILES", r[1])) + "</span><div class=\"k\">" + esc(r[0]) + "</div><div class=\"d\" hidden>" + fmt(t(r[2])) + "</div>");
      tile.addEventListener("click", function () {
        var d = tile.querySelector(".d"), open = d.hasAttribute("hidden");
        if (open) d.removeAttribute("hidden"); else d.setAttribute("hidden", "");
        tile.setAttribute("aria-expanded", open ? "true" : "false");
      });
      grid.appendChild(tile);
    });
    main.appendChild(grid);
    main.appendChild(el("p", { "class": "lede" }, fmt(t("START_REPO_NOTE"))));
    main.appendChild(el("h3", null, esc(t("START_READING_HEADING"))));
    var ro = el("div", { "class": "card" });
    ro.innerHTML = list(["START_READING_1", "START_READING_2", "START_READING_3", "START_READING_4", "START_READING_5", "START_READING_6", "START_READING_7"], "reading");
    main.appendChild(ro);
  }

  var activeDiagrams = [];
  function pageLab(main) {
    main.appendChild(el("h2", null, esc(t("LAB_TITLE"))));
    main.appendChild(el("p", { "class": "lede" }, fmt(t("LAB_LEDE"))));
    DIAGRAMS.forEach(function (d) {
      main.appendChild(el("h3", null, esc(t(d.title))));
      main.appendChild(el("p", null, fmt(t(d.intro))));
      activeDiagrams.push(renderDiagram(d, main));
    });
    main.appendChild(el("h3", null, esc(t("LAB_SIM_HEADING"))));
    main.appendChild(el("p", null, fmt(t("LAB_SIM_INTRO"))));
    renderSim(main);
  }

  function pageModule(main, m) {
    main.appendChild(el("h2", null, esc(t(m.title))));
    main.appendChild(el("p", { "class": "lede" }, fmt(t(m.blurb))));
    var why = el("div", { "class": "card why" });
    why.innerHTML = "<h4>" + esc(t("WHY_HEADING")) + "</h4><p>" + fmt(t(m.why)) + "</p><div class=\"qtype\">" + esc(t("READ_ALONGSIDE")) + "</div><ul class=\"files\">" +
      m.read.map(function (r) { return "<li>" + fmt("`" + tx(r) + "`") + "</li>"; }).join("") + "</ul>";
    main.appendChild(why);
    var ms = el("div", { "class": "modscore", "data-mod": m.id });
    ms.innerHTML = "<span></span>";
    var rs = el("button", { type: "button", "class": "iconbtn" }, esc(t("RESET_MODULE")));
    rs.addEventListener("click", function () {
      if (!confirm(t("RESET_MODULE_CONFIRM", [t(m.title)]))) return;
      m.questions.forEach(function (q) { delete progress.q[q.id]; });
      save(); route();
    });
    ms.appendChild(rs);
    main.appendChild(ms);
    m.questions.forEach(function (q, i) { main.appendChild(renderQuestion(q, i + 1)); });
    var idx = MODULES.indexOf(m);
    var nav = el("div", { "class": "actions" });
    if (idx + 1 < MODULES.length) nav.appendChild(el("a", { "class": "btn", href: "#/" + MODULES[idx + 1].id }, esc(t("NEXT_PAGE", [t(MODULES[idx + 1].title)]))));
    else nav.appendChild(el("a", { "class": "btn", href: "#/mixed" }, esc(t("NEXT_PAGE", [t("MIXED_TITLE")]))));
    main.appendChild(nav);
  }

  function pageMixed(main) {
    main.appendChild(el("h2", null, esc(t("MIXED_TITLE"))));
    main.appendChild(el("p", { "class": "lede" }, fmt(t("MIXED_LEDE"))));
    var again = el("button", { type: "button", "class": "btn" }, esc(t("MIXED_DRAW")));
    again.addEventListener("click", function () { route(); });
    main.appendChild(again);
    var pool = [];
    MODULES.forEach(function (m) { m.questions.forEach(function (q) { if (q.type === "single" || q.type === "multi") pool.push(q); }); });
    var seed = String(Date.now());
    var picks = shuffle(pool.map(function (_, i) { return i; }), seed).slice(0, 10);
    picks.forEach(function (pi, n) {
      var q = pool[pi];
      var copy = {};
      for (var k in q) copy[k] = q[k];
      main.appendChild(renderQuestion(copy, n + 1));
    });
  }

  function pageGlossary(main) {
    main.appendChild(el("h2", null, esc(t("GLOSSARY_TITLE"))));
    main.appendChild(el("p", { "class": "lede" }, fmt(t("GLOSSARY_LEDE"))));
    var dl = el("dl", { "class": "gloss card" });
    GLOSSARY.forEach(function (g) { dl.appendChild(el("dt", null, esc(t(g[0])))); dl.appendChild(el("dd", null, fmt(t(g[1])))); });
    main.appendChild(dl);
  }

  /* ── router + chrome ───────────────────────────────────────────────────────── */
  function buildNav() {
    var nav = document.querySelector("nav.side");
    nav.innerHTML = "";
    function link(id, label, badge) {
      var a = el("a", { href: "#/" + id, "data-id": id }, "<span>" + esc(t(label)) + "</span>" + (badge !== undefined ? "<span class=\"badge\">" + badge + "</span>" : ""));
      nav.appendChild(a);
    }
    nav.appendChild(el("div", { "class": "group" }, esc(t("NAV_ORIENTATION"))));
    link("start", "NAV_START"); link("lab", "LAB_TITLE"); link("glossary", "GLOSSARY_TITLE");
    nav.appendChild(el("div", { "class": "group" }, esc(t("NAV_QUIZ"))));
    MODULES.forEach(function (m) { link(m.id, m.title, "0/" + m.questions.length); });
    link("mixed", "MIXED_TITLE");
    nav.appendChild(el("div", { "class": "group" }, esc(t("NAV_PROGRESS"))));
    var reset = el("button", { type: "button", "class": "iconbtn spaced" }, esc(t("RESET_ALL")));
    reset.addEventListener("click", function () {
      if (!confirm(t("RESET_ALL_CONFIRM"))) return;
      progress = { q: {} }; save(); route();
    });
    nav.appendChild(reset);
  }
  function route() {
    activeDiagrams.forEach(function (d) { d.stop(); });
    activeDiagrams = [];
    var id = (location.hash.replace(/^#\/?/, "") || "start");
    var main = document.querySelector("main");
    main.innerHTML = "";
    var m = MODULES.filter(function (x) { return x.id === id; })[0];
    if (m) pageModule(main, m);
    else if (id === "lab") pageLab(main);
    else if (id === "glossary") pageGlossary(main);
    else if (id === "mixed") pageMixed(main);
    else { id = "start"; pageStart(main); }
    document.querySelectorAll("nav.side a").forEach(function (a) {
      if (a.dataset.id === id) a.setAttribute("aria-current", "page"); else a.removeAttribute("aria-current");
    });
    document.querySelector("nav.side").classList.remove("open");
    var title = m ? m.title : ({ lab: "LAB_TITLE", glossary: "GLOSSARY_TITLE", mixed: "MIXED_TITLE" }[id] || "NAV_START");
    document.title = t("DOC_TITLE", [t(title)]);
    refreshScores();
    window.scrollTo(0, 0);
    var h = main.querySelector("h2"); if (h) { h.setAttribute("tabindex", "-1"); h.focus({ preventScroll: true }); }
  }
  function initTheme() {
    var saved = null;
    try { saved = localStorage.getItem(THEME_KEY); } catch (e) { }
    var dark = saved ? saved === "dark" : (window.matchMedia && matchMedia("(prefers-color-scheme: dark)").matches);
    document.documentElement.setAttribute("data-theme", dark ? "dark" : "light");
    var btn = document.querySelector(".theme-toggle");
    function label() { btn.textContent = t(document.documentElement.getAttribute("data-theme") === "dark" ? "THEME_LIGHT" : "THEME_DARK"); }
    label();
    btn.addEventListener("click", function () {
      var next = document.documentElement.getAttribute("data-theme") === "dark" ? "light" : "dark";
      document.documentElement.setAttribute("data-theme", next);
      try { localStorage.setItem(THEME_KEY, next); } catch (e) { }
      label();
    });
  }
  /* The language menu offers the tutorial's locales, each named in its own language (tutorial/locales/<bcp47>.json). */
  var LOCALE_NAMES = {
    "en": "LOCALE_NAME_EN", "en-GB": "LOCALE_NAME_EN_GB", "es-419": "LOCALE_NAME_ES_419", "ca": "LOCALE_NAME_CA",
    "zh-Hans": "LOCALE_NAME_ZH_HANS", "ar": "LOCALE_NAME_AR", "fr": "LOCALE_NAME_FR", "hi": "LOCALE_NAME_HI",
    "bn": "LOCALE_NAME_BN", "id": "LOCALE_NAME_ID", "ru": "LOCALE_NAME_RU"
  };
  var RTL = ["ar"];
  function initLanguage() {
    document.documentElement.setAttribute("lang", LOCALE);
    document.documentElement.setAttribute("dir", RTL.indexOf(LOCALE.split("-")[0]) >= 0 ? "rtl" : "ltr");
    var sel = el("select", { "class": "lang", "aria-label": t("LANGUAGE") });
    Object.keys(LOCALES).sort().forEach(function (code) {
      var opt = el("option", { value: code, lang: code }, esc(t(LOCALE_NAMES[code] || code)));
      if (code === LOCALE) opt.selected = true;
      sel.appendChild(opt);
    });
    sel.addEventListener("change", function () {
      try { localStorage.setItem(LANG_KEY, sel.value); } catch (e) { }
      var search = location.search.replace(/([?&])lang=[^&#]*&?/, "$1").replace(/[?&]$/, "");
      location.search = search + (search ? "&" : "?") + "lang=" + encodeURIComponent(sel.value);
    });
    var theme = document.querySelector(".theme-toggle");
    theme.parentNode.insertBefore(sel, theme);
    document.querySelector(".top h1").textContent = t("APP_TITLE");
    var menu = document.querySelector(".menu-toggle");
    menu.textContent = t("MENU");
    document.querySelector("nav.side").setAttribute("aria-label", t("NAV_LABEL"));
  }
  document.addEventListener("DOMContentLoaded", function () {
    /* Without the generated strings there is nothing to show: index.html carries the one instruction that says so. */
    if (!LOCALES) { document.getElementById("no-strings").removeAttribute("hidden"); return; }
    initLanguage();
    initTheme();
    buildNav();
    document.querySelector(".menu-toggle").addEventListener("click", function () {
      var n = document.querySelector("nav.side"); n.classList.toggle("open");
      this.setAttribute("aria-expanded", n.classList.contains("open") ? "true" : "false");
    });
    window.addEventListener("hashchange", route);
    route();
  });
})();
