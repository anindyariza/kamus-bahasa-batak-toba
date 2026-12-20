// ui.js - lapisan tampilan. Tidak memanggil API sendiri.
// api.js mendengarkan event dari form dan meneruskan hasil lewat window.UI.
(() => {
  const $ = (id) => document.getElementById(id);

  const q = $("q");
  const form = $("search-form");
  const list = $("suggest");
  const status = $("status");
  const results = $("results");
  const entry = $("entry");
  const notFound = $("not-found");
  const nfTitle = $("nf-title");
  const nfText = $("nf-text");
  const nfActions = $("nf-actions");
  const ulos = $("ulos");
  const gim = $("gimmick");
  const gImg = $("g-img");
  const gVideo = $("g-video");
  const gCap = $("g-cap");
  const gClose = $("g-close");
  const copyBtn = $("copy-entry");
  const copyLabel = $("copy-label");
  const copyStatus = $("copy-status");
  const clearBtn = $("clear-q");
  const swapBtn = $("swap");
  const pageRegions = document.querySelectorAll(
    "header.hero, main, footer.footer",
  );

  const LANG = {
    "id-bt": ["Indonesia", "Batak Toba"],
    "bt-id": ["Batak Toba", "Indonesia"],
  };
  const HINT = {
    "id-bt": "Ketik kata Indonesia…",
    "bt-id": "Ketik kata Batak Toba…",
  };
  // Contoh lema harus ada di data/toba_batak_dengan_keterangan-v2.csv
  const TRY = {
    "id-bt": [
      { q: "makan", a: "mangan" },
      { q: "rumah", a: "bagas" },
      { q: "kasih", a: "holong" },
      { q: "air", a: "aek" },
    ],
    "bt-id": [
      { q: "horas", a: "selamat" },
      { q: "tulang", a: "paman" },
      { q: "holong", a: "cinta" },
      { q: "aek", a: "air" },
    ],
  };
  const IDLE =
    "Ketik kata untuk mulai mencari, atau pilih contoh kata di atas.";

  let dir = "id-bt";
  let items = [];
  let active = -1;
  let currentEntry = null;
  let copyResetTimer = null;
  let gimmickToken = 0;
  let lastFocus = null;

  const emit = (name, detail) =>
    document.dispatchEvent(new CustomEvent(name, { detail }));

  function el(tag, className, text) {
    const node = document.createElement(tag);
    if (className) node.className = className;
    if (text !== undefined && text !== null) node.textContent = String(text);
    return node;
  }

  function replay(node) {
    node.classList.remove("in");
    void node.offsetWidth;
    node.classList.add("in");
  }

  function uniqueStrings(values) {
    const seen = new Set();
    const out = [];
    values.forEach((value) => {
      if (typeof value !== "string") return;
      const trimmed = value.trim();
      if (!trimmed) return;
      const normalized = trimmed.toLocaleLowerCase("id-ID");
      if (seen.has(normalized)) return;
      seen.add(normalized);
      out.push(trimmed);
    });
    return out;
  }

  function splitTerms(value) {
    return String(value || "")
      .split(";")
      .map((part) => part.trim())
      .filter(Boolean);
  }

  function syncClear() {
    if (clearBtn) clearBtn.hidden = q.value.length === 0;
  }

  // Status dan pemuatan
  function setLoading(on, message) {
    ulos.classList.toggle("weaving", on);
    results.classList.toggle("is-loading", on);
    results.setAttribute("aria-busy", String(on));
    if (on) status.textContent = message || "Mencari…";
  }

  function setStats(stats) {
    const container = $("hero-stats");
    if (!container || !stats || !Number.isFinite(stats.entries)) return;
    const format = new Intl.NumberFormat("id-ID");
    $("stat-entries").textContent = format.format(stats.entries);
    $("stat-batak").textContent = format.format(Number(stats.batakKeys) || 0);
    $("stat-indo").textContent = format.format(Number(stats.indoKeys) || 0);
    container.hidden = false;
  }

  // Salin hasil
  function resetCopy() {
    clearTimeout(copyResetTimer);
    copyBtn.classList.remove("copied");
    copyLabel.textContent = "Salin";
    copyBtn.setAttribute("aria-label", "Salin hasil ke papan klip");
    copyStatus.textContent = "";
  }

  function buildCopyText(current) {
    const { data, terms, parts, senses, example, direction } = current;
    const [from, to] = LANG[direction];
    const lines = [
      `${data.key} (${from} → ${to}): ${terms.join("; ")}`,
    ];
    if (parts.length) lines.push(`Kelas kata: ${parts.join(", ")}`);
    senses.forEach((sense, index) => {
      const prefix = senses.length > 1 ? `Makna ${index + 1}` : "Makna";
      const label = sense.term ? `${prefix} (${sense.term})` : prefix;
      if (sense.makna) lines.push(`${label}: ${sense.makna}`);
      if (sense.penggunaan)
        lines.push(`Penggunaan: ${sense.penggunaan}`);
    });
    if (example) lines.push(`Contoh: ${example}`);
    return lines.join("\n");
  }

  async function copyText(text) {
    if (navigator.clipboard && window.isSecureContext) {
      try {
        await navigator.clipboard.writeText(text);
        return;
      } catch (error) {
        // Izin clipboard bisa ditolak; lanjut ke cara cadangan di bawah.
      }
    }
    const previous = document.activeElement;
    const area = document.createElement("textarea");
    area.value = text;
    area.setAttribute("readonly", "");
    area.className = "sr";
    document.body.append(area);
    area.focus();
    area.select();
    try {
      if (!document.execCommand("copy")) throw new Error("copy failed");
    } finally {
      area.remove();
      if (previous instanceof HTMLElement) previous.focus();
    }
  }

  copyBtn.addEventListener("click", async () => {
    if (!currentEntry) return;
    clearTimeout(copyResetTimer);
    try {
      await copyText(buildCopyText(currentEntry));
      copyBtn.classList.add("copied");
      copyLabel.textContent = "Tersalin";
      copyBtn.setAttribute("aria-label", "Hasil berhasil disalin");
      copyStatus.textContent = "Hasil disalin ke papan klip.";
    } catch (error) {
      copyLabel.textContent = "Gagal";
      copyStatus.textContent = "Gagal menyalin hasil. Salin secara manual.";
    }
    copyResetTimer = setTimeout(() => {
      copyBtn.classList.remove("copied");
      copyLabel.textContent = "Salin";
      copyBtn.setAttribute("aria-label", "Salin hasil ke papan klip");
    }, 2000);
  });

  // Data hasil
  function collectSenses(data, direction) {
    const matches = Array.isArray(data.matches) ? data.matches : [];
    if (matches.length) {
      return matches.map((match, index) => ({
        term:
          (direction === "id-bt" ? match.toba_batak : match.indonesian) ||
          data.key ||
          "",
        pos: match.kelas_kata || (index === 0 ? data.kelas || "" : ""),
        makna: match.makna || (index === 0 ? data.makna || "" : ""),
        penggunaan:
          match.penggunaan || (index === 0 ? data.penggunaan || "" : ""),
        contoh: match.contoh || "",
      }));
    }
    return [
      {
        term: splitTerms(data.translation)[0] || "",
        pos: data.kelas || data.kelas_kata || "",
        makna: data.makna || "",
        penggunaan: data.penggunaan || "",
        contoh: data.contoh || "",
      },
    ];
  }

  function collectTerms(data, senses) {
    const translationTerms = splitTerms(data.translation);
    const alternatives = Array.isArray(data.artiAlternatif)
      ? data.artiAlternatif
      : [];
    const matchedTerms = senses.map((sense) => sense.term);
    const terms = uniqueStrings([
      ...(translationTerms.length ? translationTerms : matchedTerms),
      ...alternatives,
      ...matchedTerms,
    ]);
    return terms.length
      ? terms
      : uniqueStrings([data.translation || data.key || ""]);
  }

  function collectParts(data, senses) {
    const raw = [];
    if (Array.isArray(data.kelasKataList)) raw.push(...data.kelasKataList);
    if (data.kelas) raw.push(data.kelas);
    if (data.kelas_kata) raw.push(data.kelas_kata);
    senses.forEach((sense) => {
      if (sense.pos) raw.push(sense.pos);
    });
    const parts = [];
    raw.forEach((value) => {
      String(value)
        .split("/")
        .forEach((piece) => {
          const part = piece.trim();
          if (
            part &&
            !parts.some(
              (existing) =>
                existing.toLocaleLowerCase("id-ID") ===
                part.toLocaleLowerCase("id-ID"),
            )
          ) {
            parts.push(part);
          }
        });
    });
    return parts;
  }

  function renderEntry(data) {
    const direction = dir;
    const [from, to] = LANG[direction];
    const senses = collectSenses(data, direction);
    const terms = collectTerms(data, senses);
    const parts = collectParts(data, senses);
    const example =
      data.contoh || senses.find((sense) => sense.contoh)?.contoh || "";

    currentEntry = { data, terms, parts, senses, example, direction };
    resetCopy();

    $("e-dir").textContent = `${from} → ${to}`;
    $("e-key").textContent = data.key || "";

    const posBox = $("e-class");
    posBox.replaceChildren(
      ...parts.map((part) => el("span", "pos", part)),
    );
    posBox.hidden = parts.length === 0;

    const entryId = $("e-id");
    if (entryId) {
      const number = Number(data.no);
      if (Number.isFinite(number) && number > 0) {
        entryId.textContent = `Entri No. ${new Intl.NumberFormat("id-ID").format(number)}`;
        entryId.hidden = false;
      } else {
        entryId.textContent = "";
        entryId.hidden = true;
      }
    }

    $("e-lang").textContent = to;
    $("e-trans-label").textContent = "Padanan";

    const termList = el("ul", "trans-list");
    if (terms.length === 1) termList.classList.add("single");
    terms.forEach((term) => termList.append(el("li", "term", term)));
    $("e-trans").replaceChildren(termList);

    const senseList = $("e-senses");
    senseList.replaceChildren();
    senses.forEach((sense, index) => {
      const item = el("li", "sense");
      const number = el(
        "span",
        "sense-number",
        String(index + 1).padStart(2, "0"),
      );
      number.setAttribute("aria-hidden", "true");

      const body = el("div", "sense-body");
      const head = el("div", "sense-head");
      if (sense.term) head.append(el("span", "sense-term", sense.term));
      if (sense.pos) head.append(el("span", "sense-pos", sense.pos));
      if (head.childNodes.length) body.append(head);

      const makna =
        sense.makna ||
        (senses.length === 1
          ? "Belum ada keterangan makna untuk lema ini."
          : "");
      if (makna) body.append(el("p", "sense-makna", makna));

      if (sense.penggunaan) {
        const usage = el("p", "sense-usage");
        usage.append(
          el("span", "sense-label", "Penggunaan"),
          el("span", "sense-usage-text", sense.penggunaan),
        );
        body.append(usage);
      }

      item.append(number, body);
      senseList.append(item);
    });

    const exampleBox = $("e-example");
    if (example) {
      exampleBox.replaceChildren(
        el("span", "sense-label", "Contoh"),
        el("span", "example-text", example),
      );
      exampleBox.hidden = false;
    } else {
      exampleBox.replaceChildren();
      exampleBox.hidden = true;
    }

    notFound.hidden = true;
    entry.hidden = false;
    replay(entry);
    syncClear();

    const count = senses.length;
    status.textContent = `Ditemukan ${count} entri untuk “${data.key}” · ${from} → ${to}.`;
  }

  function showNotFound(detail) {
    currentEntry = null;
    resetCopy();
    entry.hidden = true;

    const direction = detail.dir === "bt-id" ? "bt-id" : "id-bt";
    const [from, to] = LANG[direction];
    const query = detail.query || "";
    const suggestions = uniqueStrings(
      Array.isArray(detail.suggestions) ? detail.suggestions : [],
    ).slice(0, 5);
    const other =
      detail.otherDirection &&
      (detail.otherDirection.dir === "id-bt" ||
        detail.otherDirection.dir === "bt-id") &&
      detail.otherDirection.dir !== direction
        ? detail.otherDirection
        : null;

    nfActions.replaceChildren();

    if (suggestions.length) {
      nfTitle.textContent = "Mungkin maksud Anda";
      nfText.textContent = `Tidak ada lema “${query}” untuk arah ${from} → ${to}. Pilih salah satu saran ejaan berikut.`;
      const suggestionBox = el("div", "notice-suggestions");
      suggestions.forEach((word) => {
        const button = el("button", "suggestion-btn", word);
        button.type = "button";
        button.setAttribute("aria-label", `Cari ${word}`);
        button.addEventListener("click", () => {
          setQuery(word);
          emit("kamus:submit", { q: word, dir: direction });
        });
        suggestionBox.append(button);
      });
      nfActions.append(suggestionBox);
    } else {
      nfTitle.textContent = "Kata belum ada di kamus";
      nfText.textContent = `Tidak ada lema “${query}” untuk arah ${from} → ${to}. Periksa ejaan atau coba kata lain.`;
    }

    if (other) {
      const otherDir = other.dir;
      const [otherFrom, otherTo] = LANG[otherDir];
      const switchBox = el("div", "notice-switch");
      switchBox.append(
        el(
          "p",
          "notice-switch-text",
          `Kata ini tersedia di arah ${otherFrom} → ${otherTo}.`,
        ),
      );
      const button = el(
        "button",
        "switch-btn",
        `Cari “${query}” di ${otherFrom} → ${otherTo}`,
      );
      button.type = "button";
      button.addEventListener("click", () => {
        setDirection(otherDir);
        replay($("dir"));
        setQuery(query);
        emit("kamus:submit", { q: query, dir: otherDir });
      });
      switchBox.append(button);
      nfActions.append(switchBox);
    }

    status.textContent = `Tidak ada hasil untuk “${query}”.`;
    notFound.hidden = false;
    replay(notFound);
    syncClear();
  }

  function showMessage(text) {
    currentEntry = null;
    entry.hidden = true;
    notFound.hidden = true;
    resetCopy();
    status.textContent = text;
    syncClear();
  }

  function showIdle() {
    showMessage(IDLE);
  }

  // Saran ejaan (autocomplete)
  function showSuggestions(words) {
    const clean = uniqueStrings(Array.isArray(words) ? words : []).slice(0, 6);
    items = clean;
    active = -1;
    list.replaceChildren();
    clean.forEach((word, index) => {
      const li = el("li", "suggest-item", word);
      li.setAttribute("role", "option");
      li.id = `opt${index}`;
      li.setAttribute("aria-selected", "false");
      li.addEventListener("mousedown", (event) => event.preventDefault());
      li.addEventListener("click", () => pick(index));
      list.append(li);
    });
    list.hidden = clean.length === 0;
    q.setAttribute("aria-expanded", String(clean.length > 0));
    q.removeAttribute("aria-activedescendant");
  }

  function mark(index) {
    active = index;
    [...list.children].forEach((li, n) => {
      li.setAttribute("aria-selected", String(n === index));
    });
    if (index >= 0) {
      q.setAttribute("aria-activedescendant", `opt${index}`);
      const activeNode = list.children[index];
      if (activeNode && typeof activeNode.scrollIntoView === "function") {
        activeNode.scrollIntoView({ block: "nearest" });
      }
    } else {
      q.removeAttribute("aria-activedescendant");
    }
  }

  function pick(index) {
    if (!items[index]) return;
    setQuery(items[index]);
    q.focus();
    submit();
  }

  // Pencarian dan arah bahasa
  function submit() {
    showSuggestions([]);
    emit("kamus:submit", { q: q.value, dir });
  }

  function renderChips() {
    const box = $("chips");
    const label = el("span", "chips-label", "Contoh lema");
    const buttons = TRY[dir].map((item) => {
      const button = el("button", "chip");
      button.type = "button";
      button.append(
        el("span", "sr", "Cari padanan"),
        el("span", "chip-source", item.q),
        el("span", "chip-target", item.a),
      );
      button.addEventListener("click", () => {
        setQuery(item.q);
        emit("kamus:submit", { q: item.q, dir });
      });
      return button;
    });
    box.replaceChildren(label, ...buttons);
  }

  function setDirection(next) {
    dir = next === "bt-id" ? "bt-id" : "id-bt";
    const [from, to] = LANG[dir];
    const opposite = dir === "id-bt" ? "bt-id" : "id-bt";
    const [oppositeFrom, oppositeTo] = LANG[opposite];
    swapBtn.dataset.dir = dir;
    swapBtn.setAttribute(
      "aria-label",
      `Tukar arah terjemahan, sekarang ${from} ke ${to}`,
    );
    swapBtn.title = `Tukar ke ${oppositeFrom} → ${oppositeTo}`;
    $("lang-from").textContent = from;
    $("lang-to").textContent = to;
    q.placeholder = HINT[dir];
    renderChips();
    showSuggestions([]);
  }

  function setQuery(value) {
    q.value = value === undefined || value === null ? "" : String(value);
    syncClear();
  }

  function swap() {
    setDirection(dir === "id-bt" ? "bt-id" : "id-bt");
    replay($("dir"));
    emit("kamus:direction", { q: q.value, dir });
    q.focus();
  }

  // Input dan keyboard
  q.addEventListener("input", () => {
    syncClear();
    emit("kamus:input", { q: q.value, dir });
  });

  q.addEventListener("keydown", (event) => {
    if (event.key === "ArrowDown" && items.length) {
      event.preventDefault();
      mark((active + 1) % items.length);
    } else if (event.key === "ArrowUp" && items.length) {
      event.preventDefault();
      mark((active - 1 + items.length) % items.length);
    } else if (event.key === "Enter" && active >= 0) {
      event.preventDefault();
      pick(active);
    } else if (event.key === "Escape") {
      if (!list.hidden) {
        event.preventDefault();
        showSuggestions([]);
      } else if (q.value) {
        event.preventDefault();
        q.value = "";
        syncClear();
        emit("kamus:input", { q: "", dir });
      }
    }
  });

  form.addEventListener("submit", (event) => {
    event.preventDefault();
    submit();
  });

  swapBtn.addEventListener("click", swap);

  clearBtn.addEventListener("click", () => {
    q.value = "";
    syncClear();
    emit("kamus:input", { q: "", dir });
    q.focus();
  });

  document.addEventListener("pointerdown", (event) => {
    if (list.hidden) return;
    if (!form.contains(event.target)) showSuggestions([]);
  });

  // Modal easter egg budaya
  function clearGimmickHandlers() {
    gVideo.onloadeddata = null;
    gVideo.onerror = null;
    gImg.onload = null;
    gImg.onerror = null;
  }

  function setPageInert(inert) {
    pageRegions.forEach((region) => {
      if (inert) region.setAttribute("inert", "");
      else region.removeAttribute("inert");
    });
  }

  function modalFocusable() {
    return [
      ...gim.querySelectorAll(
        "button:not([disabled]), a[href], video[controls], audio[controls]",
      ),
    ].filter((node) => !node.hidden && node.getClientRects().length > 0);
  }

  function openGimmick(detail) {
    return new Promise((resolve) => {
      const token = ++gimmickToken;
      let settled = false;
      let timer = null;

      const settle = (ok) => {
        if (settled) return;
        settled = true;
        clearTimeout(timer);
        if (token === gimmickToken) clearGimmickHandlers();
        if (!ok || token !== gimmickToken) {
          if (token === gimmickToken) {
            gImg.hidden = true;
            gVideo.hidden = true;
          }
          resolve(false);
          return;
        }
        gCap.textContent = detail.keterangan || "";
        const activeNode = document.activeElement;
        lastFocus =
          activeNode instanceof HTMLElement && activeNode !== document.body
            ? activeNode
            : null;
        gim.hidden = false;
        document.body.classList.add("modal-open");
        setPageInert(true);
        replay(gim);
        gClose.focus();
        resolve(true);
      };

      clearGimmickHandlers();
      gVideo.pause();
      try {
        gVideo.currentTime = 0;
      } catch (error) {
        /* video belum punya metadata */
      }
      gImg.hidden = true;
      gVideo.hidden = true;
      gCap.textContent = "";

      if (detail.video) {
        gVideo.hidden = false;
        gVideo.onloadeddata = () => settle(true);
        gVideo.onerror = () => settle(false);
        gVideo.src = detail.video;
        gVideo.load();
      } else if (detail.foto) {
        gImg.hidden = false;
        gImg.onload = () => settle(true);
        gImg.onerror = () => settle(false);
        gImg.alt = detail.keterangan || "";
        gImg.src = detail.foto;
      } else {
        settle(false);
        return;
      }
      timer = setTimeout(() => settle(false), 10000);
    });
  }

  function closeGimmick() {
    gimmickToken++;
    clearGimmickHandlers();
    if (gim.hidden) return;
    gim.hidden = true;
    gim.classList.remove("in");
    gVideo.pause();
    try {
      gVideo.currentTime = 0;
    } catch (error) {
      /* abaikan */
    }
    gImg.hidden = true;
    gVideo.hidden = true;
    gCap.textContent = "";
    document.body.classList.remove("modal-open");
    setPageInert(false);
    const activeNode = lastFocus;
    const target =
      activeNode &&
      document.contains(activeNode) &&
      activeNode.getClientRects().length > 0 &&
      !activeNode.closest("[inert]")
        ? activeNode
        : q;
    lastFocus = null;
    if (target && typeof target.focus === "function") target.focus();
    emit("kamus:gimmick-close");
  }

  gClose.addEventListener("click", closeGimmick);
  gim.addEventListener("click", (event) => {
    if (
      event.target === gim ||
      (event.target instanceof HTMLElement &&
        event.target.classList.contains("gimmick-inner"))
    ) {
      closeGimmick();
    }
  });

  // Capture phase agar Escape dan Tab tetap tertangkap saat fokus berada
  // di dalam kontrol native <video>/<audio>.
  document.addEventListener(
    "keydown",
    (event) => {
      if (gim.hidden) return;
      if (event.key === "Escape") {
        event.preventDefault();
        closeGimmick();
        return;
      }
      if (event.key !== "Tab") return;
      const focusable = modalFocusable();
      if (!focusable.length) {
        event.preventDefault();
        gClose.focus();
        return;
      }
      const first = focusable[0];
      const last = focusable[focusable.length - 1];
      const current = document.activeElement;
      if (!gim.contains(current)) {
        event.preventDefault();
        (event.shiftKey ? last : first).focus();
      } else if (event.shiftKey && current === first) {
        event.preventDefault();
        last.focus();
      } else if (!event.shiftKey && current === last) {
        event.preventDefault();
        first.focus();
      }
    },
    true,
  );

  setDirection("id-bt");
  syncClear();

  window.UI = {
    setLoading,
    setStats,
    showIdle,
    showMessage,
    showEntry: renderEntry,
    showNotFound,
    showSuggestions,
    setDirection,
    getDirection: () => dir,
    setQuery,
    openGimmick,
    closeGimmick,
  };
})();
