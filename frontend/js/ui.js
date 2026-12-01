// ui.js — lapisan tampilan (Anin). Tidak memanggil API sendiri.
// Jonas: dengarkan event 'kamus:input' / 'kamus:submit', lalu panggil fungsi window.UI di bawah.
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
  let items = [],
    active = -1;

  const emit = (name, detail) =>
    document.dispatchEvent(new CustomEvent(name, { detail }));
  const replay = (el) => {
    el.classList.remove("in");
    void el.offsetWidth;
    el.classList.add("in");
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

  // Interaksi
  function pick(i) {
    q.value = items[i];
    showSuggestions([]);
    emit("kamus:submit", { q: q.value });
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
  q.addEventListener("input", () => emit("kamus:input", { q: q.value }));
  q.addEventListener("keydown", (e) => {
    if (e.key === "ArrowDown" && items.length) {
      e.preventDefault();
      mark((active + 1) % items.length);
    } else if (e.key === "ArrowUp" && items.length) {
      e.preventDefault();
      mark((active - 1 + items.length) % items.length);
    } else if (e.key === "Enter") {
      e.preventDefault();
      active >= 0
        ? pick(active)
        : (showSuggestions([]), emit("kamus:submit", { q: q.value }));
    } else if (e.key === "Escape") showSuggestions([]);
  });
  $("g-close").addEventListener("click", closeGimmick);
  gim.addEventListener("click", (e) => {
    if (e.target === gim) closeGimmick();
  });
  document.addEventListener("keydown", (e) => {
    if (e.key === "Escape" && !gim.hidden) closeGimmick();
  });

  window.UI = {
    setLoading,
    showMessage,
    showEntry,
    showSuggestions,
    openGimmick,
    closeGimmick,
  };

  // Mode demo (hanya untuk pratinjau): buka index.html?demo — dihapus saat api.js Jonas terpasang.
  if (new URLSearchParams(location.search).has("demo")) {
    const D = {
      horas: { key: "horas", translation: "selamat", kelas: "seruan" },
      ulos: { key: "ulos", translation: "kain adat", kelas: "nomina" },
      gondang: {
        key: "gondang",
        translation: "musik tradisional",
        kelas: "nomina",
      },
      tortor: { key: "tortor", translation: "tarian adat", kelas: "nomina" },
    };
    let t;
    document.addEventListener("kamus:input", (e) => {
      clearTimeout(t);
      const v = e.detail.q.trim().toLowerCase();
      if (!v) {
        showSuggestions([]);
        showMessage("Ketik sebuah kata untuk mulai mencari.");
        return;
      }
      t = setTimeout(
        () => showSuggestions(Object.keys(D).filter((k) => k.startsWith(v))),
        280,
      );
    });
    document.addEventListener("kamus:submit", (e) => {
      const raw = e.detail.q.trim(),
        v = raw.toLowerCase();
      if (!v) return;
      setLoading(true);
      setTimeout(() => {
        setLoading(false);
        D[v]
          ? showEntry(D[v])
          : showMessage(
              `“${raw}” belum ada di kamus. Periksa ejaan atau coba kata lain.`,
            );
      }, 900);
    });
  }
})();