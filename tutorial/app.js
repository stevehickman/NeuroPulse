/*
 * NeurOne codebase tutorial: the page engine. Classic script (not a module) so the page works from file://.
 * Reads window.TUTORIAL_MODULES (questions.js) and window.TUTORIAL_DIAGRAMS / TUTORIAL_SIM (diagrams.js).
 * Progress is kept in localStorage only; nothing leaves the browser.
 */
(function () {
  "use strict";

  var MODULES = window.TUTORIAL_MODULES || [];
  var DIAGRAMS = window.TUTORIAL_DIAGRAMS || [];
  var SIM = window.TUTORIAL_SIM;
  var STORE_KEY = "neurone-tutorial-v1";
  var THEME_KEY = "neurone-tutorial-theme";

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
  var TYPE_LABEL = { single: "Choose one", multi: "Choose all that apply", order: "Put in order", walk: "Multi-step walkthrough" };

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
    var t = totals();
    var meter = document.querySelector(".top .meter > span");
    if (meter) meter.style.width = (t.total ? (100 * t.done / t.total) : 0) + "%";
    var sc = document.querySelector(".top .score");
    if (sc) sc.textContent = t.right + " correct · " + t.done + "/" + t.total + " answered";
    MODULES.forEach(function (m) {
      var b = document.querySelector('nav.side a[data-id="' + m.id + '"] .badge');
      if (b) { var s = moduleScore(m); b.textContent = s.right + "/" + s.total; }
    });
    var ms = document.querySelector(".modscore");
    if (ms && ms.dataset.mod) {
      var mm = MODULES.filter(function (x) { return x.id === ms.dataset.mod; })[0];
      if (mm) { var s2 = moduleScore(mm); ms.querySelector("span").textContent = s2.right + " correct of " + s2.total + " (" + s2.done + " answered)"; }
    }
  }

  /* ── question renderers ────────────────────────────────────────────────────── */
  function renderQuestion(q, num) {
    var card = el("section", { "class": "card q", id: "q-" + q.id, "aria-labelledby": "qp-" + q.id });
    card.appendChild(el("div", { "class": "qhead" },
      "<span class=\"qtype\">" + esc(TYPE_LABEL[q.type] || q.type) + "</span><span class=\"qtype\">Q" + num + "</span>"));
    card.appendChild(el("p", { "class": "prompt", id: "qp-" + q.id }, fmt(q.prompt)));
    if (q.code) card.appendChild(el("pre", null, "<code>" + esc(q.code) + "</code>"));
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
    var opts = el("div", { "class": "opts", role: "group", "aria-label": "Options" });
    var buttons = spec.options.map(function (text, i) {
      var b = el("button", { type: "button", "class": "opt" + (multi ? " multi" : ""), "aria-pressed": "false" },
        "<span class=\"mark\" aria-hidden=\"true\"></span><span>" + fmt(text) + "</span>");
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
    var check = el("button", { type: "button", "class": "btn", disabled: "disabled" }, "Check answer");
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
      verdict.textContent = correct ? "Correct" : (multi ? "Not quite: dashed = a right answer you missed" : "Not quite");
      explainHost.appendChild(explainBox(spec.explain, spec.cite || q.cite));
      if (!fromStore) {
        var retry = el("button", { type: "button", "class": "btn ghost" }, "Try again");
        retry.addEventListener("click", function () { renderChoice(q, host, key, spec, onGraded, null, afterGrade); });
        actions.appendChild(retry);
        onGraded({ correct: correct, chosen: sel });
      } else {
        var retry2 = el("button", { type: "button", "class": "btn ghost" }, "Try again");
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
    if (cite && cite.length) box.appendChild(el("div", { "class": "cite" }, "Read: " + cite.map(fmt).join(" · ")));
    return box;
  }

  function renderOrder(q, host) {
    host.innerHTML = "";
    var p = progress.q[q.id];
    var order = (p && p.done && p.order) ? p.order.slice() : shuffle(q.options.map(function (_, i) { return i; }), q.id);
    var list = el("ol", { "class": "order-list", "aria-label": "Steps; use the arrows to reorder" });
    host.appendChild(list);
    var actions = el("div", { "class": "actions" });
    var check = el("button", { type: "button", "class": "btn" }, "Check order");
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
        li.appendChild(el("span", { "class": "txt" }, fmt(q.options[optIdx])));
        if (!locked) {
          var mv = el("span", { "class": "mv" });
          var up = el("button", { type: "button", "aria-label": "Move step " + (pos + 1) + " up" }, "▲");
          var dn = el("button", { type: "button", "aria-label": "Move step " + (pos + 1) + " down" }, "▼");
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
      verdict.textContent = correct ? "Correct order" : "Not quite: green steps are in the right place";
      if (!correct) {
        var ol = "<p><strong>Correct order</strong></p><ol>" + q.options.map(function (o) { return "<li>" + fmt(o) + "</li>"; }).join("") + "</ol>";
        explainHost.appendChild(el("div", { "class": "explain" }, ol));
      }
      explainHost.appendChild(explainBox(q.explain, q.cite));
      var retry = el("button", { type: "button", "class": "btn ghost" }, "Try again");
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
    var pills = el("div", { "class": "steps", "aria-label": "Steps" });
    host.appendChild(pills);
    var stage = el("div");
    host.appendChild(stage);

    function drawPills(cur) {
      pills.innerHTML = "";
      q.steps.forEach(function (_, i) {
        var s = state.steps[i];
        var cls = s ? (s.correct ? "ok" : "bad") : (i === cur ? "cur" : "");
        pills.appendChild(el("span", { "class": cls }, "Step " + (i + 1)));
      });
    }
    function show(i) {
      drawPills(i);
      stage.innerHTML = "";
      if (i >= q.steps.length) { finish(); return; }
      var step = q.steps[i];
      stage.appendChild(el("p", { "class": "prompt" }, "Step " + (i + 1) + " of " + q.steps.length + ": " + fmt(step.prompt)));
      if (step.code) stage.appendChild(el("pre", null, "<code>" + esc(step.code) + "</code>"));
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
          var next = el("button", { type: "button", "class": "btn" }, i + 1 < q.steps.length ? "Next step →" : "Finish walkthrough");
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
        "Walkthrough complete: " + right + " of " + q.steps.length + " steps right on the first try."));
      if (q.cite) stage.appendChild(explainBox("Sources for this walkthrough.", q.cite));
      var again = el("button", { type: "button", "class": "btn ghost" }, "Restart walkthrough");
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
    var s = svg("svg", { viewBox: "0 0 " + d.width + " " + d.height, role: "img", "aria-label": d.title });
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
        var len = Math.hypot(pts[1][0] - pts[0][0], pts[1][1] - pts[0][1]);
        var tip = svg("title", {}); tip.textContent = e[2]; g.appendChild(tip);
        /* a label wider than its edge would sit under the boxes: those edges keep the label as a tooltip only */
        if (len >= e[2].length * 7.5 + 30) {
          var t = svg("text", { x: (pts[0][0] + pts[1][0]) / 2 + 4, y: (pts[0][1] + pts[1][1]) / 2 - 5 });
          t.textContent = e[2]; g.appendChild(t);
        }
      }
      s.appendChild(g);
      edgeEls[e[0] + ">" + e[1]] = g;
    });
    d.nodes.forEach(function (n) {
      var g = svg("g", { "class": "node", tabindex: "0", role: "button", "aria-label": n.label + ": " + n.sub });
      g.appendChild(svg("rect", { x: n.x, y: n.y, width: n.w, height: n.h }));
      var t1 = svg("text", { x: n.x + n.w / 2, y: n.y + n.h / 2 - 4, "text-anchor": "middle" }); t1.textContent = n.label;
      var t2 = svg("text", { x: n.x + n.w / 2, y: n.y + n.h / 2 + 15, "text-anchor": "middle", "class": "sub" }); t2.textContent = n.sub;
      g.appendChild(t1); g.appendChild(t2);
      g.addEventListener("click", function () { select(n.id); });
      g.addEventListener("keydown", function (ev) { if (ev.key === "Enter" || ev.key === " ") { ev.preventDefault(); select(n.id); } });
      s.appendChild(g);
      nodeEls[n.id] = g;
    });
    wrap.appendChild(s);

    var ctl = el("div", { "class": "dctl" });
    var prev = el("button", { type: "button", "class": "btn ghost" }, "◀ Back");
    var play = el("button", { type: "button", "class": "btn" }, "▶ Play the flow");
    var next = el("button", { type: "button", "class": "btn ghost" }, "Step ▶");
    var reset = el("button", { type: "button", "class": "btn ghost" }, "Reset");
    var counter = el("span", { "class": "qtype" });
    [prev, play, next, reset, counter].forEach(function (b) { ctl.appendChild(b); });
    wrap.appendChild(ctl);
    var caption = el("div", { "class": "caption", role: "status", "aria-live": "polite" }, "Press <strong>Play</strong> or <strong>Step</strong> to follow the flow, or click any box for its detail and the files behind it.");
    wrap.appendChild(caption);
    var detail = el("div", { "class": "card detail" }, "<p class=\"lede\">Click a box to see what it does and where it lives in the repository.</p>");
    wrap.appendChild(detail);
    host.appendChild(wrap);

    var cur = -1, timer = null;
    function paint() {
      Object.keys(nodeEls).forEach(function (k) { nodeEls[k].classList.remove("on"); });
      Object.keys(edgeEls).forEach(function (k) { edgeEls[k].classList.remove("on"); });
      if (cur >= 0) {
        var st = d.steps[cur];
        st.on.forEach(function (id) { if (nodeEls[id]) nodeEls[id].classList.add("on"); if (edgeEls[id]) edgeEls[id].classList.add("on"); });
        caption.innerHTML = "<strong>" + (cur + 1) + ".</strong> " + fmt(st.say);
        counter.textContent = "Step " + (cur + 1) + " of " + d.steps.length;
      } else { counter.textContent = ""; }
      prev.disabled = cur <= 0; next.disabled = cur >= d.steps.length - 1;
    }
    function go(i) { cur = Math.max(0, Math.min(d.steps.length - 1, i)); paint(); }
    function stop() { if (timer) { clearInterval(timer); timer = null; } play.textContent = "▶ Play the flow"; }
    prev.addEventListener("click", function () { stop(); go(cur - 1); });
    next.addEventListener("click", function () { stop(); go(cur + 1); });
    reset.addEventListener("click", function () { stop(); cur = -1; paint(); caption.innerHTML = "Reset. Press <strong>Play</strong> to run it again."; });
    play.addEventListener("click", function () {
      if (timer) { stop(); return; }
      if (cur >= d.steps.length - 1) cur = -1;
      go(cur + 1);
      play.textContent = "❚❚ Pause";
      timer = setInterval(function () { if (cur >= d.steps.length - 1) { stop(); return; } go(cur + 1); }, 2600);
    });
    function select(id) {
      var n = byId[id];
      Object.keys(nodeEls).forEach(function (k) { nodeEls[k].classList.toggle("sel", k === id); });
      detail.innerHTML = "<h4>" + esc(n.label) + " <span class=\"qtype\">" + esc(n.sub) + "</span></h4><p>" + fmt(n.detail) + "</p>" +
        "<div class=\"qtype\">Files</div><ul class=\"files\">" + n.files.map(function (f) { return "<li>" + fmt("`" + f + "`") + "</li>"; }).join("") + "</ul>";
    }
    paint();
    return { stop: stop };
  }

  /* ── safety-gate simulator (teaching model of np_safety_main.c) ───────────── */
  function renderSim(host) {
    var box = el("div", { "class": "card" });
    box.appendChild(el("h3", { style: "margin-top:0" }, "Safety-gate simulator"));
    box.appendChild(el("p", { "class": "lede" }, fmt("Pick the channels the hub **requests** and the conditions on the safety MCU, then read the trace: one grant, then gates that can only remove. This is a simplified teaching model of the gate order in `firmware/safety_mcu/src/np_safety_main.c`. It is not the firmware, and the firmware wins.")));
    var grid = el("div", { "class": "sim" });
    var left = el("div"), right = el("div");
    grid.appendChild(left); grid.appendChild(right); box.appendChild(grid);
    host.appendChild(box);

    var req = { PBM_CRANIAL: true, TDCS: true, VNS_HRV: true, VISUAL: true, CVNS: true };
    var cond = {};
    SIM.conditions.forEach(function (c) { cond[c.id] = c.def; });

    var fsCh = el("fieldset"); fsCh.appendChild(el("legend", null, "Requested channels (from the hub)"));
    SIM.channels.forEach(function (ch) {
      var id = "simch-" + ch.id;
      var lab = el("label", { "for": id });
      var cb = el("input", { type: "checkbox", id: id });
      cb.checked = !!req[ch.id];
      cb.addEventListener("change", function () { req[ch.id] = cb.checked; run(); });
      lab.appendChild(cb); lab.appendChild(document.createTextNode(ch.label));
      fsCh.appendChild(lab);
    });
    var fsCo = el("fieldset"); fsCo.appendChild(el("legend", null, "Conditions on the safety MCU"));
    SIM.conditions.forEach(function (c) {
      var id = "simco-" + c.id;
      if (c.kind === "select") {
        var lab = el("label", { "for": id, style: "flex-direction:column;gap:2px" }, esc(c.label));
        var sel = el("select", { id: id });
        c.options.forEach(function (o) { var opt = el("option", { value: o[0] }, esc(o[1])); if (o[0] === c.def) opt.selected = true; sel.appendChild(opt); });
        sel.addEventListener("change", function () { cond[c.id] = sel.value; run(); });
        lab.appendChild(sel); fsCo.appendChild(lab);
      } else {
        var lab2 = el("label", { "for": id });
        var cb = el("input", { type: "checkbox", id: id });
        cb.checked = !!c.def;
        cb.addEventListener("change", function () { cond[c.id] = cb.checked; run(); });
        lab2.appendChild(cb); lab2.appendChild(document.createTextNode(c.label));
        fsCo.appendChild(lab2);
      }
    });
    left.appendChild(fsCh); left.appendChild(fsCo);
    var out = el("div", { "aria-live": "polite" });
    right.appendChild(out);

    function names(set) { return set.length ? set.map(function (id) { return SIM.channels.filter(function (c) { return c.id === id; })[0].label; }).join(", ") : "none"; }
    function run() {
      var trace = [], status = [];
      var requested = SIM.channels.filter(function (c) { return req[c.id]; }).map(function (c) { return c.id; });
      var g = [];
      function remove(pred, fn, why) {
        var cut = g.filter(pred);
        g = g.filter(function (id) { return cut.indexOf(id) < 0; });
        trace.push({ fn: fn, cls: cut.length ? "cut" : "", text: cut.length ? why + " Withheld: " + names(cut) + "." : "No change." });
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
          trace.push({ fn: "np_spi_watchdog_tick()", cls: "cut", text: "Live heartbeat, but an all-channel fault is active (FAULT / THERMAL / CHARGE / SIG_PENDING), so **nothing** is granted." });
        } else {
          g = requested.slice();
          var cardiacCut = cond.cardiac ? g.filter(function (id) { return ch(id).cardiac; }) : [];
          g = g.filter(function (id) { return cardiacCut.indexOf(id) < 0; });
          trace.push({ fn: "np_spi_watchdog_tick()", cls: "grant", text: "The **only grant**: granted = requested (" + names(requested) + ")." + (cardiacCut.length ? " Cardiac cutoff withholds only " + names(cardiacCut) + "." : "") });
        }
      } else {
        g = requested.slice();
        trace.push({ fn: "np_spi_watchdog_tick()", cls: "", text: (cond.beat === "replay" ? "Frames are well formed but replayed, so they are not acted on and do not reset the watchdog." : "No heartbeat arrives.") + " The last grant stands only until the watchdog expires." });
      }
      if (cond.beat !== "live") {
        status.push("WATCHDOG", "CUTOFF");
        var before = g.slice(); g = [];
        trace.push({ fn: "np_spi_watchdog_check()", cls: before.length ? "cut" : "", text: "1.5 s without a live heartbeat: granted = 0, WATCHDOG + CUTOFF. Withheld: " + names(before) + "." });
      } else trace.push({ fn: "np_spi_watchdog_check()", cls: "", text: "Watchdog fresh. No change." });

      if (cond.tick) { var b2 = g.slice(); g = []; trace.push({ fn: "np_spi_watchdog_tick_liveness()", cls: b2.length ? "cut" : "", text: "SysTick disagrees with TIM2: all-channel FAULT latched (slot TICK); only a reset clears it." + (b2.length ? " Withheld: " + names(b2) + "." : "") }); }
      else trace.push({ fn: "np_spi_watchdog_tick_liveness()", cls: "", text: "SysTick and TIM2 agree. No change." });

      if (cond.thermal) {
        var bt = g.slice(); g = [];
        trace.push({ fn: "np_thermal_interlock_tick()", cls: "cut", text: "Over-temperature latches THERMAL + CUTOFF. A cranial sense domain cuts the PBM lattice at once (the hub NTC cuts everything), and while THERMAL is set the heartbeat grants nothing on any channel, until the sensor cools 7 °C (the hysteresis) below the cutoff." + (bt.length ? " Withheld: " + names(bt) + "." : "") });
      } else trace.push({ fn: "np_thermal_interlock_tick()", cls: "", text: "Every NTC below the cutoff. No change." });
      remove(function (id) { return cond.cardiac && ch(id).cardiac; }, "np_cardiac_interlock_tick()", "Cardiac cutoff holds cervical VNS only.");
      remove(function (id) { return cond.geomLost && ch(id).geom; }, "np_charge_monitor_geom_gate()", "Geometry required but the area frame never arrived: the modality never starts.");
      remove(function (id) { return cond.undeclared && ch(id).electrical; }, "np_charge_monitor_decl_gate()", "Undeclared electrical channel: an unmonitored channel must not be energised.");
      remove(function (id) { return cond.impFail && ch(id).imp; }, "np_impedance_check_gate()", "Impedance-checked channel has not passed this session.");
      remove(function (id) { return !cond.t2 && ch(id).t2; }, "np_tier_identity_gate()", "Unit is not a verified T2: every T2 line is withheld.");
      if (cond.charge) {
        var bc = g.slice(); g = [];
        trace.push({ fn: "np_charge_monitor_tick()", cls: "cut", text: "DC session budget exhausted: CHARGE is latched, and every heartbeat grants nothing on any channel until the next session starts, when `np_charge_monitor_reset_session()` clears it." + (bc.length ? " Withheld: " + names(bc) + "." : "") });
      } else trace.push({ fn: "np_charge_monitor_tick()", cls: "", text: "DC budgets within their limits. No change." });
      trace.push({ fn: "np_gpio_mgr_apply()", cls: g.length ? "grant" : "cut", text: "Drive the enables: " + (g.length ? names(g) + " LOW (enabled); everything else HIGH." : "every line HIGH (disabled).") });

      var uniq = status.filter(function (s, i) { return status.indexOf(s) === i; });
      out.innerHTML = "";
      var ol = el("ol", { "class": "trace" });
      trace.forEach(function (t) { ol.appendChild(el("li", { "class": t.cls }, "<div class=\"fn\">" + esc(t.fn) + "</div>" + fmt(t.text))); });
      out.appendChild(ol);
      out.appendChild(el("div", { "class": "statusbits" }, "status: " + (uniq.length ? uniq.join(" | ") : "OK")));
      var lines = el("div", { "class": "lines" });
      SIM.channels.forEach(function (c) {
        var on = g.indexOf(c.id) >= 0;
        lines.appendChild(el("div", { "class": "line " + (on ? "on" : "off") }, esc(c.label) + ": " + (on ? "ENABLED" : "off")));
      });
      out.appendChild(lines);
    }
    run();
  }

  /* ── pages ─────────────────────────────────────────────────────────────────── */
  var REPO = [
    ["firmware/", 570, "C, two safety classes. `safety_mcu/` is Class C (STM32G071, bare-metal); `hub_control/`, `application/`, `bootloader/` and the modality modules are Class B (i.MX RT1062, FreeRTOS). Host tests run on your machine."],
    ["common/", 404, "The lowest layer. `npps-core/` (Rust: parser, validator, compiler, crypto primitives), `npps-jni`/`npps-ffi` bindings, `core/` (Kotlin Multiplatform: consent, session, signing), `npps/constants.json`, `lib/` (TypeScript)."],
    ["app/", 342, "`NeurOneUI/` is the one Compose Multiplatform UI (desktop, iOS, web hosts); `web/` (React + Vite); `android/`; `NeurOneShared/` holds files common to apps (golden test data, resources)."],
    ["docs/", 352, "Controlled documents (`np_*_NNN.md`, indexed in `np_dhf_001.md`), `reference/` (CLAUDE.md's detail files), `status/` (open items, decision log, registers), `revisions/` (fragments), `human-input/` (questions for people), `external-facing/` (documents for parties outside NeurOne)."],
    ["protocols/", 77, "Shipped `.npps` presets and registries (conditions, zones, wavelength rules)."],
    ["scripts/", 73, "The gates (`check-*.ts`), generators (`sync-*.ts`), `req-trace.ts`, `assign-revisions.ts`. Run with `bun`."],
    ["editscripts/", 51, "Generated scripts used to edit documents. Not for human consumption (README)."],
    ["npps/", 37, "NPPS grammar and fixtures."],
    ["simulator/", 68, "Browser helmet simulator (ES modules + a Node server); runs the Rust core via WASM. See `simulator/HOWTO.md`."],
    ["ci/", 28, "Test partitions and floors, `required-checks.txt`, SQL schema constraint tests for SHDR and warranty."],
    [".github/", 25, "Workflows: firmware, safety MCU, web, Android, Kotlin/iOS, simulator, tooling, `assign-revisions`, `warranty-nojoin`, CodeQL…"],
    ["infra/", 63, "Fleet, analytics and read-log infrastructure (`fleet/`, `posthog/`, `read-log-aws/`)."],
    ["locales/", 12, "The only committed copy of user-facing text: 11 locales plus metadata (§17)."],
    ["cad/", 7, "The helmet scan and the CAD parts list, with its dependency graph."],
    ["tutorial/", 6, "This tutorial: a learning aid, not a controlled document."],
    ["hardware/", 3, "Machine-readable hardware models: the helmet surface, the PBM power and thermal model, the socket map."]
  ];
  var GLOSSARY = [
    ["UHDR", "User Health Data Record: anything that tells you something about the person. Owned by the user; NeurOne never accesses it (§5.1)."],
    ["SHDR", "System Health Data Record: device condition only, linked to device ID plus an opaque warranty token, never to a user. Owned by NeurOne."],
    ["HDR", "Never use this for a health record: it does not say whose (§16). (In LittleFS and NVRAM docs, `HDR` means a binary header, which is fine.)"],
    ["T1 / T2", "NeurOne Home (FDA-exempt wellness, 8 modalities) and NeurOne Pro (510(k) target, 11 modalities). T1 → T2 is a new unit, never a conversion (§1)."],
    ["Safety MCU", "STM32G071, bare-metal, IEC 62304 Class C. Owns every stimulation enable line (§4.2)."],
    ["Hub / main processor", "NXP i.MX RT1062 running FreeRTOS, Class B. Runs sessions and requests channels."],
    ["NPPS / .npps", "The protocol language. One implementation: `common/npps-core` (Rust)."],
    ["Hub descriptor", "The compiled, signed binary form of a protocol that the hub runs (NP-FW-HUB-001 section 4)."],
    ["OI-…", "Open item, e.g. `OI-SWCI-49`. Lives in `docs/status/pending-decisions.md`, which a PR edits only through a fragment's `## OPEN` section."],
    ["REQ-…", "A requirement row in a controlled document. Tests tag it: `@verifies REQ-X-NN#part` (§21)."],
    ["UC-…", "A row in the unjustified-choices register: a figure with no derivation, measurement or external citation (§19)."],
    ["DHF", "Design History File. `docs/np_dhf_001.md` is the single maintained index of controlled documents, gated by `check-dhf-index.ts`."],
    ["Fragment", "`docs/revisions/pending/<slug>.md`: how a PR records revisions, decision-log entries, open-item edits and CLAUDE.md history. Applied at merge."],
    ["Principal", "The person whose rulings settle locked decisions (dated, e.g. \"the principal, 2026-11-20\")."],
    ["L1–L4", "Research consent layers: L1 contact, L2 category (9 areas), L3 blanket, L4 results. Layers are not screens (§6.2)."],
    ["Warranty owner", "Whoever registered the device (possibly a clinic). Consents to SHDR, per helmet. Not assumed to be the wearer (§6.0)."],
    ["Refuse, never reshape", "A protocol outside a ceiling is rejected before signing, never clamped (§3)."],
    ["Fixed shape", "Output whose form does not depend on a sensitive predicate. The cure for conditional-redaction oracles (§5.1 rule 2)."],
    ["SOUP", "Software of unknown provenance (IEC 62304): third-party code, listed in registers such as `docs/np_soup_rust_001.md`."],
    ["Gate", "A `scripts/check-*.ts` check run in CI. Each header names what it scans (`CI-Scan-Paths`) and has a `--self-test`."]
  ];

  function pageStart(main) {
    main.appendChild(el("h2", null, "Learn the NeurOne codebase"));
    main.appendChild(el("p", { "class": "lede" }, "An interactive tour of the repository: how data and control flow, why the rules are shaped the way they are, and how to land a change. Every answer cites the file to read next."));
    var why = el("div", { "class": "card why" });
    why.innerHTML = "<h4>Why this matters</h4><p>" + fmt("NeurOne is a closed-loop neuromodulation wearable in a pre-tooling design phase: firmware for two processors, a Rust core, apps on five hosts, and a few hundred controlled documents that are the regulatory record. Most of the code looks ordinary. What makes it unusual is that almost every rule exists because a specific failure happened once, and the rules interact. This tutorial teaches those reasons, because rules learned without them get broken in the first PR.") + "</p>";
    main.appendChild(why);
    main.appendChild(el("h3", null, "The three constraints that decide whether an answer is safe to give"));
    var c = el("div", { "class": "card" });
    c.innerHTML = "<ol>" + [
      "**Every T1 configuration is gross-margin negative and every cost figure is a floor.** Retail is unlocked, and no price may be set before `OI-HEXTILE-06`. Never quote a price, BOM, COGS or GM% without reading `docs/np_cost_001.md`. (This tutorial quotes none.)",
      "**UHDR is never accessible to NeurOne.** When in doubt about a new field, it is UHDR.",
      "**The safety MCU owns every stimulation enable line.** No app-side path may bypass it."
    ].map(function (x) { return "<li>" + fmt(x) + "</li>"; }).join("") + "</ol>";
    main.appendChild(c);
    main.appendChild(el("h3", null, "How to use this tutorial"));
    var how = el("div", { "class": "card" });
    how.innerHTML = "<ol>" + [
      "Start with the **Dataflow lab**: play each flow, click the boxes, then break things in the safety-gate simulator.",
      "Take the modules in order: Code → Architecture → How to make a change → Code review → Tradeoffs → Legal & regulatory → How choices interact. Later modules assume earlier ones.",
      "Wrong answers are the point. Every explanation names the file to read; open it next to the page.",
      "Your progress is saved in this browser only (localStorage). Nothing is sent anywhere, and the page works offline."
    ].map(function (x) { return "<li>" + fmt(x) + "</li>"; }).join("") + "</ol>";
    main.appendChild(how);
    main.appendChild(el("h3", null, "Repository map: click a folder"));
    var grid = el("div", { "class": "grid" });
    REPO.forEach(function (r) {
      var t = el("button", { type: "button", "class": "tile", "aria-expanded": "false" },
        "<span class=\"n\">" + r[1] + " files</span><div class=\"k\">" + esc(r[0]) + "</div><div class=\"d\" hidden>" + fmt(r[2]) + "</div>");
      t.addEventListener("click", function () {
        var d = t.querySelector(".d"), open = d.hasAttribute("hidden");
        if (open) d.removeAttribute("hidden"); else d.setAttribute("hidden", "");
        t.setAttribute("aria-expanded", open ? "true" : "false");
      });
      grid.appendChild(t);
    });
    main.appendChild(grid);
    main.appendChild(el("p", { "class": "lede" }, fmt("Counts are tracked files per top-level folder on `origin/main` at `5693d066` (2026-12-06), this folder included (`git ls-files`).")));
    main.appendChild(el("h3", null, "Reading order for a new engineer"));
    var ro = el("div", { "class": "card" });
    ro.innerHTML = "<ol class=\"reading\">" + [
      "`CLAUDE.md`: the invariants. Each section names the file that holds the detail. A section that names a file is a pointer, not a summary.",
      "`BUILDING.md`: the exact commands CI runs.",
      "`firmware/safety_mcu/src/np_safety_main.c`: read the main loop top to bottom; the comments are the design.",
      "`common/npps-core/README.md`: why one core, and how it is verified.",
      "`docs/reference/data-architecture-detail.md` and `docs/reference/consent-engine.md`: the per-field rulings and consent layers.",
      "`docs/revisions/README.md`: how a change is numbered.",
      "`docs/reference/claude-md-revision-history.md`: **why** an invariant reads the way it does. Read it before reopening anything a revision settled."
    ].map(function (x) { return "<li>" + fmt(x) + "</li>"; }).join("") + "</ol>";
    main.appendChild(ro);
  }

  var activeDiagrams = [];
  function pageLab(main) {
    main.appendChild(el("h2", null, "Dataflow lab"));
    main.appendChild(el("p", { "class": "lede" }, "Three flows and a simulator. Play each flow step by step, click any box for its detail and source files, then use the simulator to see which gate holds which line."));
    DIAGRAMS.forEach(function (d) {
      main.appendChild(el("h3", null, esc(d.title)));
      main.appendChild(el("p", null, fmt(d.intro)));
      activeDiagrams.push(renderDiagram(d, main));
    });
    main.appendChild(el("h3", null, "The safety MCU main loop: one grant, many removals"));
    main.appendChild(el("p", null, fmt("Order is critical. Every interlock that reduces `granted_mask` runs **before** charge accumulation (so only granted channels accrue charge) and before the GPIO write. Try: request cervical VNS on a T1 unit, then set a cardiac cutoff, then lose the waveform frame.")));
    renderSim(main);
  }

  function pageModule(main, m) {
    main.appendChild(el("h2", null, esc(m.title)));
    main.appendChild(el("p", { "class": "lede" }, fmt(m.blurb)));
    var why = el("div", { "class": "card why" });
    why.innerHTML = "<h4>Why this matters</h4><p>" + fmt(m.why) + "</p><div class=\"qtype\">Read alongside</div><ul class=\"files\">" +
      m.read.map(function (r) { return "<li>" + fmt("`" + r + "`") + "</li>"; }).join("") + "</ul>";
    main.appendChild(why);
    var ms = el("div", { "class": "modscore", "data-mod": m.id });
    ms.innerHTML = "<span></span>";
    var rs = el("button", { type: "button", "class": "iconbtn" }, "Reset this module");
    rs.addEventListener("click", function () {
      if (!confirm("Clear your answers for “" + m.title + "”?")) return;
      m.questions.forEach(function (q) { delete progress.q[q.id]; });
      save(); route();
    });
    ms.appendChild(rs);
    main.appendChild(ms);
    m.questions.forEach(function (q, i) { main.appendChild(renderQuestion(q, i + 1)); });
    var idx = MODULES.indexOf(m);
    var nav = el("div", { "class": "actions" });
    if (idx + 1 < MODULES.length) nav.appendChild(el("a", { "class": "btn", href: "#/" + MODULES[idx + 1].id }, "Next: " + esc(MODULES[idx + 1].title) + " →"));
    else nav.appendChild(el("a", { "class": "btn", href: "#/mixed" }, "Next: Mixed review →"));
    main.appendChild(nav);
  }

  function pageMixed(main) {
    main.appendChild(el("h2", null, "Mixed review"));
    main.appendChild(el("p", { "class": "lede" }, "Ten questions drawn from every module, single and multiple choice. Answers count toward their home module. Draw again for a new set."));
    var again = el("button", { type: "button", "class": "btn" }, "Draw 10 new questions");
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
    main.appendChild(el("h2", null, "Glossary"));
    main.appendChild(el("p", { "class": "lede" }, "The project's own words. Naming rules are in `docs/np_conv_001.md`."));
    var dl = el("dl", { "class": "gloss card" });
    GLOSSARY.forEach(function (g) { dl.appendChild(el("dt", null, esc(g[0]))); dl.appendChild(el("dd", null, fmt(g[1]))); });
    main.appendChild(dl);
  }

  /* ── router + chrome ───────────────────────────────────────────────────────── */
  function buildNav() {
    var nav = document.querySelector("nav.side");
    nav.innerHTML = "";
    function link(id, label, badge) {
      var a = el("a", { href: "#/" + id, "data-id": id }, "<span>" + esc(label) + "</span>" + (badge !== undefined ? "<span class=\"badge\">" + badge + "</span>" : ""));
      nav.appendChild(a);
    }
    nav.appendChild(el("div", { "class": "group" }, "Orientation"));
    link("start", "Start here"); link("lab", "Dataflow lab"); link("glossary", "Glossary");
    nav.appendChild(el("div", { "class": "group" }, "Quiz modules"));
    MODULES.forEach(function (m) { link(m.id, m.title, "0/" + m.questions.length); });
    link("mixed", "Mixed review");
    nav.appendChild(el("div", { "class": "group" }, "Progress"));
    var reset = el("button", { type: "button", "class": "iconbtn", style: "margin:4px 10px" }, "Reset all progress");
    reset.addEventListener("click", function () {
      if (!confirm("Clear every answer in this tutorial?")) return;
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
    var title = m ? m.title : ({ lab: "Dataflow lab", glossary: "Glossary", mixed: "Mixed review" }[id] || "Start here");
    document.title = title + " · NeurOne codebase tutorial";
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
    function label() { btn.textContent = document.documentElement.getAttribute("data-theme") === "dark" ? "☀ Light" : "☾ Dark"; }
    label();
    btn.addEventListener("click", function () {
      var next = document.documentElement.getAttribute("data-theme") === "dark" ? "light" : "dark";
      document.documentElement.setAttribute("data-theme", next);
      try { localStorage.setItem(THEME_KEY, next); } catch (e) { }
      label();
    });
  }
  document.addEventListener("DOMContentLoaded", function () {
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
