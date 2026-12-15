// @file    phone.js
// @brief   Mockups: adds the system parts to every .phone (status bar, tab bar, keyboard, home indicator, annotations)
// @author  Drazen Plavsic
// @date    2026-12-22
//
// Attributes on .phone:
//   data-tab="dash|entries|outbox|settings"  shows the tab bar with this tab active
//   data-out="2" / data-out-state="pending"  badge on the outbox tab (rejected = red, pending = blue)
//   data-lang="en"                            English tab labels
//   data-net="off"                            no network in the status bar
//   data-kb="decimal|email|text|search"       system keyboard at the bottom
//   data-ann="safe thumb kb"                  annotation overlays: safe areas, thumb zones, keyboard
//   data-copy="id"                            copies the screen of the .phone with this id
(() => {
    const labels = {
        de: ["Übersicht", "Buchungen", "Warteschlange", "Einstellungen"],
        en: ["Overview", "Entries", "Outbox", "Settings"],
    };
    const tabs = ["dash", "entries", "outbox", "settings"];
    const glyphs = ["◫", "☰", "⇅", "⚙"];
    const rows = {
        text: ["qwertzuiopü", "asdfghjklöä", "⇧yxcvbnm⌫"],  // German layout
        email: ["qwertzuiop", "asdfghjkl", "⇧yxcvbnm⌫"],
    };
    const el = (cls, html) => {
        const e = document.createElement("div");
        e.className = cls;
        e.innerHTML = html;
        return e;
    };

    function keyboard(kind, lang) {
        if (kind === "decimal") {
            const keys = [["1", ""], ["2", "ABC"], ["3", "DEF"], ["4", "GHI"], ["5", "JKL"], ["6", "MNO"],
                          ["7", "PQRS"], ["8", "TUV"], ["9", "WXYZ"], [",", ""], ["0", ""], ["⌫", ""]];
            return el("keyboard keyboard--decimal", keys.map(([k, s], i) =>
                `<span class="k${i === 9 || i === 11 ? " fn" : ""}">${k}${s ? `<small>${s}</small>` : ""}</span>`).join(""));
        }
        const r = rows[kind === "email" ? "email" : "text"];
        const key = (c) => c === "⇧" || c === "⌫" ? `<span class="k w">${c}</span>` : `<span class="k">${c}</span>`;
        const go = { search: lang === "en" ? "search" : "Suchen", email: lang === "en" ? "next" : "Weiter", text: lang === "en" ? "done" : "Fertig" }[kind] || "Fertig";
        const bottom = kind === "email"
            ? `<span class="k w">123</span><span class="k w">@</span><span class="k sp">Leerzeichen</span><span class="k w">.</span><span class="k go">${go}</span>`
            : `<span class="k w">123</span><span class="k w">☺</span><span class="k sp">Leerzeichen</span><span class="k go">${go}</span>`;
        return el("keyboard", r.map((row, i) => `<div class="kr${kind === "email" && i === 1 ? " inset" : ""}">${[...row].map(key).join("")}</div>`).join("") + `<div class="kr">${bottom}</div>`);
    }

    // data-copy="id": same screen as #id, e.g. to draw the annotations on a second copy
    for (const p of document.querySelectorAll(".phone[data-copy]")) {
        const src = document.getElementById(p.dataset.copy);
        p.innerHTML = src.innerHTML;
        for (const k of ["tab", "out", "outState", "lang", "net", "kb"]) {
            if (src.dataset[k] && !p.dataset[k]) p.dataset[k] = src.dataset[k];
        }
    }

    for (const p of document.querySelectorAll(".phone")) {
        const off = p.dataset.net === "off";
        const lang = p.dataset.lang === "en" ? "en" : "de";
        p.prepend(el("sbar", `<span class="clock">14:32</span><span class="island"></span><span class="sicons"><i class="sig${off ? " is-off" : ""}"><b></b><b></b><b></b><b></b></i><span class="wifi${off ? " is-off" : ""}">${off ? "✈" : "◠"}</span><i class="bat"><b></b></i></span>`));

        if (p.dataset.kb) p.append(keyboard(p.dataset.kb, lang));

        if (p.dataset.tab) {
            const badge = p.dataset.out ? `<span class="tb${p.dataset.outState === "pending" ? " is-pending" : ""}">${p.dataset.out}</span>` : "";
            p.append(el("tabbar", tabs.map((t, i) =>
                `<span class="ti${t === p.dataset.tab ? " is-on" : ""}"><span class="tg">${glyphs[i]}</span>${labels[lang][i]}${t === "outbox" ? badge : ""}</span>`).join("")));
        }
        p.append(el("home", ""));

        const ann = (p.dataset.ann || "").split(/\s+/);
        if (ann.includes("thumb")) {
            p.append(el("ov ov-thumb", `<span class="z3">schwer erreichbar</span><i class="z2"><span>erreichbar</span></i><i class="z1"><span>Daumenzone · Hauptaktionen</span></i>`));
        }
        if (ann.includes("safe")) {
            p.append(el("ov ov-safe t", "<span>safe-area-inset-top 47</span>"));
            p.append(el("ov ov-safe b", "<span>safe-area-inset-bottom 34</span>"));
        }
        if (ann.includes("kb")) {
            const kb = p.querySelector(".keyboard");
            const bar = p.querySelector(".actionbar");
            if (kb) {
                const o = el("ov-kb", `<span>${bar ? "Layout schrumpft · Aktion bleibt über der Tastatur" : "Layout schrumpft über der Tastatur"}</span>`);
                const top = (bar || kb).offsetTop;
                o.style.top = top - 4 + "px";
                o.style.height = p.clientHeight - top - 40 + "px";
                p.append(o);
            }
        }
    }
})();
