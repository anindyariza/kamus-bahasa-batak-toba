// Integrasi UI ke API kamus lokal.
(() => {
  const API = "/api";
  let suggestTimer;
  let directionTimer;
  let suggestController;
  let activeController;
  let requestId = 0;

  async function request(path, signal) {
    const response = await fetch(`${API}${path}`, {
      headers: { Accept: "application/json" },
      signal,
    });
    const data = await response.json().catch(() => ({}));
    if (!response.ok) {
      const error = new Error(data.error || `HTTP ${response.status}`);
      error.status = response.status;
      throw error;
    }
    return data;
  }

  function cancelSuggestions() {
    clearTimeout(suggestTimer);
    if (suggestController) suggestController.abort();
    suggestController = null;
  }

  document.addEventListener("kamus:input", (event) => {
    cancelSuggestions();
    const { q, dir } = event.detail;
    const query = q.trim();
    if (!query) {
      window.UI.showSuggestions([]);
      window.UI.showMessage("Ketik sebuah kata untuk mulai mencari.");
      return;
    }

    suggestTimer = setTimeout(async () => {
      const controller = new AbortController();
      suggestController = controller;
      try {
        const params = new URLSearchParams({ q: query, dir, limit: "6" });
        const data = await request(`/suggest?${params}`, controller.signal);
        if (!controller.signal.aborted) {
          window.UI.showSuggestions(data.suggestions || []);
        }
      } catch (error) {
        if (error.name !== "AbortError") console.error("Gagal mengambil saran:", error);
      } finally {
        if (suggestController === controller) suggestController = null;
      }
    }, 250);
  });

  async function search(q, dir) {
    const query = q.trim();
    if (!query) {
      window.UI.showMessage("Masukkan kata yang ingin dicari.");
      return;
    }

    if (activeController) activeController.abort();
    const controller = new AbortController();
    activeController = controller;
    const currentRequest = ++requestId;
    window.UI.setLoading(true);
    try {
      const params = new URLSearchParams({ q: query, dir });
      const data = await request(`/search?${params}`, controller.signal);
      if (currentRequest === requestId) {
        window.UI.showEntry(data);
        document.dispatchEvent(
          new CustomEvent("kamus:entry", { detail: { entry: data, dir } }),
        );
      }
    } catch (error) {
      if (error.name === "AbortError") return;
      if (currentRequest !== requestId) return;
      if (error.status === 404) {
        window.UI.showMessage(`“${query}” belum ada di kamus. Periksa ejaan atau coba kata lain.`);
      } else {
        console.error("Gagal menghubungi API kamus:", error);
        window.UI.showMessage("Tidak dapat menghubungi server kamus. Pastikan backend sedang berjalan.");
      }
    } finally {
      if (currentRequest === requestId) {
        activeController = null;
        window.UI.setLoading(false);
      }
    }
  }

  document.addEventListener("kamus:submit", (event) => {
    clearTimeout(directionTimer);
    cancelSuggestions();
    search(event.detail.q, event.detail.dir);
  });

  // UI juga mengirim kamus:submit saat arah ditukar. Tunda event ini satu
  // giliran agar satu pertukaran arah hanya menghasilkan satu pencarian.
  document.addEventListener("kamus:direction", (event) => {
    clearTimeout(directionTimer);
    directionTimer = setTimeout(() => {
      cancelSuggestions();
      if (event.detail.q.trim()) search(event.detail.q, event.detail.dir);
    }, 0);
  });
})();
