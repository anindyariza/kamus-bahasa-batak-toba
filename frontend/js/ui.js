// ui.js — lapisan tampilan (Anin). Tidak memanggil API sendiri.
// Jonas: dengarkan 'kamus:input', 'kamus:submit', 'kamus:direction' (detail berisi { q, dir }), lalu panggil window.UI.
// dir = 'id-bt' (Indonesia → Batak Toba) atau 'bt-id' (Batak Toba → Indonesia).
(() => {
  const $ = (id) => document.getElementById(id);
  const q = $("q"),
    list = $("suggest"),
    status = $("status"),
    entry = $("entry"),
    ulos = $("ulos"),
    gim = $("gimmick"),
    gImg = $("g-img"),
    gCap = $("g-cap");
  const LANG = {
    "id-bt": ["Indonesia", "Batak Toba"],
    "bt-id": ["Batak Toba", "Indonesia"],
  };
  const HINT = {
    "id-bt": "Ketik kata Indonesia…",
    "bt-id": "Ketik kata Batak Toba…",
  };
  const TRY = {
    "id-bt": ["selamat", "kain adat", "musik tradisional", "tarian adat"],
    "bt-id": ["horas", "ulos", "gondang", "tortor"],
  };
  const IDLE = "Ketik sebuah kata untuk mulai mencari.";
  let items = [],
    active = -1,
    dir = "id-bt";

  const emit = (name, detail) =>
    document.dispatchEvent(new CustomEvent(name, { detail }));
  const replay = (el) => {
    el.classList.remove("in");
    void el.offsetWidth;
    el.classList.add("in");
  };
  const submit = () => {
    showSuggestions([]);
    emit("kamus:submit", { q: q.value, dir });
  };

  // Tampilan
  function setLoading(on) {
    // pita ulos “menenun” selama mencari
    ulos.classList.toggle("weaving", on);
    entry.setAttribute("aria-busy", String(on));
    if (on) status.textContent = "Mencari…";
  }
  function showMessage(text) {
    entry.hidden = true;
    status.textContent = text;
  }
  function showEntry(d) {
    // d: { key, translation, kelas?, contoh? }
    status.textContent = "";
    $("e-key").textContent = d.key;
    $("e-class").textContent = d.kelas || "";
    $("e-lang").textContent = LANG[dir][1];
    $("e-trans").textContent = d.translation;
    $("e-example").textContent = d.contoh || "";
    entry.hidden = false;
    replay(entry);
  }
  function showSuggestions(words) {
    // words: array string
    items = words.slice(0, 6);
    active = -1;
    list.replaceChildren();
    items.forEach((w, i) => {
      const li = document.createElement("li");
      li.role = "option";
      li.id = "opt" + i;
      li.textContent = w;
      li.addEventListener("mousedown", (e) => {
        e.preventDefault();
        pick(i);
      });
      list.append(li);
    });
    list.hidden = !items.length;
    q.setAttribute("aria-expanded", String(!list.hidden));
    q.removeAttribute("aria-activedescendant");
  }
  function openGimmick(d) {
    // d: { foto, keterangan }; resolve(true) saat gambar selesai dimuat
    return new Promise((resolve) => {
      gImg.onload = () => {
        gCap.textContent = d.keterangan || "";
        gim.hidden = false;
        replay(gim);
        $("g-close").focus();
        resolve(true);
      };
      gImg.onerror = () => resolve(false);
      gImg.alt = d.keterangan || "";
      gImg.src = d.foto;
    });
  }
  function closeGimmick() {
    gim.hidden = true;
    gim.classList.remove("in");
    q.focus();
    emit("kamus:gimmick-close");
  }

  // Contoh kata (chip) mengikuti arah terjemahan
  function renderChips() {
    const box = $("chips"),
      label = document.createElement("span");
    label.textContent = "Coba kata ini:";
    box.replaceChildren(
      label,
      ...TRY[dir].map((w) => {
        const b = document.createElement("button");
        b.type = "button";
        b.textContent = w;
        b.addEventListener("click", () => {
          q.value = w;
          submit();
        });
        return b;
      }),
    );
  }

  // Tombol tukar arah
  function swap() {
    dir = dir === "id-bt" ? "bt-id" : "id-bt";
    $("swap").dataset.dir = dir;
    $("lang-from").textContent = LANG[dir][0];
    $("lang-to").textContent = LANG[dir][1];
    replay($("dir"));
    q.placeholder = HINT[dir];
    renderChips();
    showSuggestions([]);
    emit("kamus:direction", { q: q.value, dir });
    q.value.trim()
      ? emit("kamus:submit", { q: q.value, dir })
      : showMessage(IDLE);
    q.focus();
  }

  // Interaksi
  function pick(i) {
    q.value = items[i];
    submit();
  }
  function mark(i) {
    [...list.children].forEach((li, n) =>
      li.setAttribute("aria-selected", String(n === i)),
    );
    active = i;
    i < 0
      ? q.removeAttribute("aria-activedescendant")
      : q.setAttribute("aria-activedescendant", "opt" + i);
  }
  q.addEventListener("input", () => emit("kamus:input", { q: q.value, dir }));
  q.addEventListener("keydown", (e) => {
    if (e.key === "ArrowDown" && items.length) {
      e.preventDefault();
      mark((active + 1) % items.length);
    } else if (e.key === "ArrowUp" && items.length) {
      e.preventDefault();
      mark((active - 1 + items.length) % items.length);
    } else if (e.key === "Enter") {
      e.preventDefault();
      active >= 0 ? pick(active) : submit();
    } else if (e.key === "Escape") showSuggestions([]);
  });
  $("swap").addEventListener("click", swap);
  $("g-close").addEventListener("click", closeGimmick);
  gim.addEventListener("click", (e) => {
    if (e.target === gim) closeGimmick();
  });
  document.addEventListener("keydown", (e) => {
    if (e.key === "Escape" && !gim.hidden) closeGimmick();
  });
  renderChips();

  window.UI = {
    setLoading,
    showMessage,
    showEntry,
    showSuggestions,
    openGimmick,
    closeGimmick,
  };

  // Mode demo (hanya untuk pratinjau): buka index.html?demo — hapus blok ini saat api.js Jonas terpasang.
  if (new URLSearchParams(location.search).has("demo")) {
    const P = [
      ["horas", "selamat", "seruan"],
      ["ulos", "kain adat", "nomina"],
      ["gondang", "musik tradisional", "nomina"],
      ["tortor", "tarian adat", "nomina"],
    ];
    const col = (d) => (d === "id-bt" ? 1 : 0); // kolom kata yang dicari
    let t;
    document.addEventListener("kamus:input", (e) => {
      clearTimeout(t);
      const v = e.detail.q.trim().toLowerCase();
      if (!v) {
        showSuggestions([]);
        showMessage(IDLE);
        return;
      }
      t = setTimeout(
        () =>
          showSuggestions(
            P.map((p) => p[col(e.detail.dir)]).filter((w) => w.startsWith(v)),
          ),
        280,
      );
    });
    document.addEventListener("kamus:submit", (e) => {
      const raw = e.detail.q.trim(),
        v = raw.toLowerCase(),
        c = col(e.detail.dir);
      if (!v) return;
      setLoading(true);
      setTimeout(() => {
        setLoading(false);
        const p = P.find((x) => x[c] === v);
        p
          ? showEntry({ key: raw, translation: p[1 - c], kelas: p[2] })
          : showMessage(
              `“${raw}” belum ada di kamus. Periksa ejaan atau coba kata lain.`,
            );
      }, 900);
    });
  }
})();