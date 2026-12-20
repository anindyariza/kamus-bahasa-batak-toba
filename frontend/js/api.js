// Integrasi UI ke API kamus lokal, saran ejaan, kata acak, dan state URL.
(() => {
  const API = "/api";
  const DEFAULT_DIR = "id-bt";
  let suggestTimer = null;
  let suggestController = null;
  let activeController = null;
  let requestId = 0;

  const ui = () => window.UI;

  async function request(path, signal) {
    const response = await fetch(`${API}${path}`, {
      headers: { Accept: "application/json" },
      signal,
    });
    let data = null;
    try {
      data = await response.json();
    } catch (error) {
      data = null;
    }
    if (!response.ok) {
      const requestError = new Error(
        (data && data.error) || `HTTP ${response.status}`,
      );
      requestError.status = response.status;
      requestError.data = data || {};
      throw requestError;
    }
    return data || {};
  }

  function cancelSuggestions() {
    clearTimeout(suggestTimer);
    suggestTimer = null;
    if (suggestController) suggestController.abort();
    suggestController = null;
  }

  function cancelActiveRequest() {
    if (activeController) {
      activeController.abort();
      activeController = null;
    }
    requestId++;
  }

  function emitEntry(entry, dir) {
    document.dispatchEvent(
      new CustomEvent("kamus:entry", { detail: { entry, dir } }),
    );
  }

  function normalizeDir(value) {
    return value === "bt-id" ? "bt-id" : DEFAULT_DIR;
  }

  // Komposisi poster membuat hasil berada di bawah lipatan; gulirkan hanya
  // saat hasil belum terlihat nyaman. Tautan langsung memakai lompatan instan.
  // Panggilan kedua setelah hasil dirender meratakan posisi saat tinggi halaman berubah.
  function revealResults(instant, force) {
    const results = document.getElementById("results");
    if (!results) return;
    const rect = results.getBoundingClientRect();
    if (force) {
      if (rect.top >= 0 && rect.top <= 28) return;
    } else if (rect.top <= window.innerHeight * 0.65) {
      return;
    }
    const reduce =
      instant ||
      window.matchMedia("(prefers-reduced-motion: reduce)").matches;
    results.scrollIntoView({
      behavior: reduce ? "auto" : "smooth",
      block: "start",
    });
  }

  // State URL: ?q=kata&dir=bt-id (arah default id-bt tidak ditulis)
  function readUrlState() {
    const params = new URLSearchParams(window.location.search);
    return {
      dir: params.get("dir") === "bt-id" ? "bt-id" : DEFAULT_DIR,
      q: (params.get("q") || "").trim(),
    };
  }

  function buildUrl(query, dir) {
    const params = new URLSearchParams();
    const cleanQuery = (query || "").trim();
    if (cleanQuery) params.set("q", cleanQuery);
    if (dir === "bt-id") params.set("dir", "bt-id");
    const search = params.toString();
    return `${window.location.pathname}${search ? `?${search}` : ""}`;
  }

  function syncUrl(query, dir, mode = "push") {
    const next = buildUrl(query, dir);
    const current = `${window.location.pathname}${window.location.search}`;
    if (next === current) return;
    const state = { q: (query || "").trim(), dir };
    if (mode === "push") window.history.pushState(state, "", next);
    else if (mode === "replace")
      window.history.replaceState(state, "", next);
  }

  async function loadStats() {
    try {
      const stats = await request("/stats");
      ui().setStats(stats);
    } catch (error) {
      // Statistik hanya pelengkap; pencarian tetap berjalan tanpanya.
    }
  }

  document.addEventListener("kamus:input", (event) => {
    cancelSuggestions();
    ui().showSuggestions([]);
    const query = (event.detail.q || "").trim();
    const dir = normalizeDir(event.detail.dir);

    if (!query) {
      cancelActiveRequest();
      ui().setLoading(false);
      ui().showIdle();
      emitEntry(null, dir);
      syncUrl("", dir, "replace");
      return;
    }

    suggestTimer = setTimeout(async () => {
      const controller = new AbortController();
      suggestController = controller;
      try {
        const params = new URLSearchParams({ q: query, dir, limit: "6" });
        const data = await request(`/suggest?${params}`, controller.signal);
        if (!controller.signal.aborted && suggestController === controller) {
          ui().showSuggestions(
            Array.isArray(data.suggestions) ? data.suggestions : [],
          );
        }
      } catch (error) {
        if (error.name !== "AbortError") {
          console.warn("Gagal mengambil saran:", error.message);
        }
      } finally {
        if (suggestController === controller) suggestController = null;
      }
    }, 220);
  });

  async function performSearch(rawQuery, rawDir, urlMode) {
    const query = (rawQuery || "").trim();
    const dir = normalizeDir(rawDir);
    const instant = urlMode === "none";

    if (!query) {
      cancelSuggestions();
      cancelActiveRequest();
      ui().setLoading(false);
      ui().showSuggestions([]);
      ui().showIdle();
      emitEntry(null, dir);
      syncUrl("", dir, "replace");
      return;
    }

    cancelSuggestions();
    if (activeController) activeController.abort();
    const controller = new AbortController();
    activeController = controller;
    const currentRequest = ++requestId;
    ui().showSuggestions([]);
    ui().setLoading(true, "Mencari…");
    revealResults(instant);

    try {
      const params = new URLSearchParams({ q: query, dir });
      const data = await request(`/search?${params}`, controller.signal);
      if (currentRequest !== requestId) return;
      ui().showEntry(data);
      revealResults(instant, true);
      emitEntry(data, dir);
      if (urlMode === "push" || urlMode === "replace") {
        syncUrl(query, dir, urlMode);
      }
    } catch (error) {
      if (error.name === "AbortError" || currentRequest !== requestId) return;
      if (error.status === 404) {
        const payload = error.data || {};
        ui().showNotFound({
          query,
          dir,
          suggestions: Array.isArray(payload.suggestions)
            ? payload.suggestions
            : [],
          otherDirection: payload.otherDirection || null,
        });
        revealResults(instant, true);
        emitEntry(null, dir);
        if (urlMode === "push" || urlMode === "replace") {
          syncUrl(query, dir, urlMode);
        }
      } else {
        console.error("Gagal menghubungi API kamus:", error);
        ui().showMessage(
          "Tidak dapat menghubungi server kamus. Pastikan backend sedang berjalan, lalu coba lagi.",
        );
        revealResults(instant, true);
        emitEntry(null, dir);
      }
    } finally {
      if (currentRequest === requestId) {
        activeController = null;
        ui().setLoading(false);
      }
    }
  }

  document.addEventListener("kamus:submit", (event) => {
    const query = (event.detail.q || "").trim();
    const dir = normalizeDir(event.detail.dir);
    cancelSuggestions();
    if (!query) {
      cancelActiveRequest();
      ui().setLoading(false);
      ui().showSuggestions([]);
      ui().showIdle();
      emitEntry(null, dir);
      syncUrl("", dir, "replace");
      return;
    }
    performSearch(query, dir, "push");
  });

  document.addEventListener("kamus:direction", (event) => {
    const query = (event.detail.q || "").trim();
    const dir = normalizeDir(event.detail.dir);
    cancelSuggestions();
    if (!query) {
      cancelActiveRequest();
      ui().setLoading(false);
      ui().showSuggestions([]);
      ui().showIdle();
      emitEntry(null, dir);
      syncUrl("", dir, "push");
      return;
    }
    performSearch(query, dir, "push");
  });

  document.getElementById("random").addEventListener("click", async () => {
    const dir = ui().getDirection();
    cancelSuggestions();
    if (activeController) activeController.abort();
    const controller = new AbortController();
    activeController = controller;
    const currentRequest = ++requestId;
    ui().showSuggestions([]);
    ui().setLoading(true, "Mengambil kata acak…");
    revealResults();

    try {
      const params = new URLSearchParams({ dir });
      const data = await request(`/random?${params}`, controller.signal);
      if (currentRequest !== requestId) return;
      ui().setQuery(data.key || "");
      ui().showEntry(data);
      revealResults(false, true);
      emitEntry(data, dir);
      syncUrl(data.key || "", dir, "push");
    } catch (error) {
      if (error.name === "AbortError" || currentRequest !== requestId) return;
      console.error("Gagal mengambil kata acak:", error);
      ui().showMessage("Gagal mengambil kata acak. Coba beberapa saat lagi.");
      revealResults(false, true);
      emitEntry(null, dir);
    } finally {
      if (currentRequest === requestId) {
        activeController = null;
        ui().setLoading(false);
      }
    }
  });

  window.addEventListener("popstate", () => {
    const state = readUrlState();
    cancelSuggestions();
    ui().setDirection(state.dir);
    ui().setQuery(state.q);
    ui().showSuggestions([]);
    if (state.q) {
      performSearch(state.q, state.dir, "none");
    } else {
      cancelActiveRequest();
      ui().setLoading(false);
      ui().showIdle();
      emitEntry(null, state.dir);
    }
  });

  function init() {
    const initial = readUrlState();
    ui().setDirection(initial.dir);
    ui().setQuery(initial.q);
    loadStats();
    if (initial.q) performSearch(initial.q, initial.dir, "none");
    else ui().showIdle();
  }

  if (document.readyState === "loading") {
    document.addEventListener("DOMContentLoaded", init);
  } else {
    init();
  }
})();
