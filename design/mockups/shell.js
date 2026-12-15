/**
 * @file    shell.js
 * @brief   Wraps a desktop mockup page in the main window (D-SHELL)
 * @author  Drazen Plavsic
 * @date    2026-12-15
 *
 * <body data-nav="dash|entries|accounts|reports"> with a <main class="content">.
 * ?state=<name> shows the elements with data-state="<name>" (a list, split by
 * spaces) and hides the other data-state elements; without it "default".
 * data-sync on <body> sets the sync status ("ok", "pending", "rejected").
 */
(function () {
  const params = new URLSearchParams(location.search);
  const state = params.get("state") || "default";
  document.addEventListener("DOMContentLoaded", () => {
    const body = document.body;
    const main = document.querySelector("main.content");
    const nav = body.dataset.nav;
    const sync = { ok: '<span class="sync"><span class="dot"></span>Synchronisiert · 18:42</span>',
                   pending: '<span class="sync sync--pending"><span class="dot"></span>1 wartet auf Sync</span>',
                   rejected: '<span class="sync sync--rejected is-link"><span class="dot"></span>1 abgelehnt</span>' }[body.dataset.sync || "ok"];
    const item = (id, icon, label) => `<div class="nav-item${id === nav ? " is-on" : ""}"><span class="ni">${icon}</span><span class="nl">${label}</span></div>`;
    const app = document.createElement("div");
    app.className = "app";
    app.innerHTML = `
      <div class="titlebar"><span></span><span>SmartFi – Privat</span><span class="wc"><i></i><i></i><i></i></span></div>
      <div class="menubar"><span>Datei</span><span${state.includes("bookmenu") ? ' class="is-open"' : ""}>Buch</span><span>Buchung</span><span>Ansicht</span><span>Hilfe</span></div>
      <div class="toolbar">
        <span class="tb primary"><span class="i">＋</span><span class="tl">Neue Buchung</span></span>
        <span class="tb"><span class="i">⇄</span><span class="tl">Umbuchung</span></span>
        <span class="tb"><span class="i">▤</span><span class="tl">Konto</span></span>
        <span class="tb"><span class="i">↻</span><span class="tl">Dauerauftrag</span></span>
        <span class="sep"></span>
        <span class="book"><span class="bi">P</span>Privat<span class="chev">▼</span></span>
        <span class="grow"></span>${sync}
      </div>
      <div class="wv"><nav class="nav">
        ${item("dash", "◉", "Übersicht")}${item("entries", "≡", "Buchungen")}${item("accounts", "▤", "Konten")}${item("reports", "▥", "Berichte")}
        <div class="nav-foot">Buch „Privat“<br>gesperrt bis 30.11.2026</div>
      </nav></div>
      <div class="statusbar"><span class="app-name">SmartFi</span><span class="now">Dienstag, 22.12.2026 · 18:45</span></div>`;
    app.querySelector(".wv").appendChild(main);
    const menu = document.getElementById("book-menu");
    if (menu) { app.querySelector(".toolbar").appendChild(menu); }
    body.prepend(app);
    if (menu) { menu.style.left = app.querySelector(".book").offsetLeft + "px"; }
    const wanted = state.split(",");
    document.querySelectorAll("[data-state]").forEach((el) => {
      if (el.dataset.state.split(" ").some((s) => wanted.includes(s))) el.classList.add("is-state");
    });
  });
})();
