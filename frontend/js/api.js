// Integrasi UI ke API kamus lokal.
(() => {
  const API = "/api";
  let suggestTimer;
  let activeController;

  async function request(path, signal) {
    const response = await fetch(`${API}${path}`, { headers: { Accept: "application/json" }, signal });
    const data = await response.json().catch(() => ({}));
    if (!response.ok) {
      const error = new Error(data.error || `HTTP ${response.status}`);
      error.status = response.status;
      throw error;
    }
    return data;
  }

  document.addEventListener("kamus:input", (event) => {
    clearTimeout(suggestTimer);
    const { q, dir } = event.detail;
    if (!q.trim()) {
      window.UI.showSuggestions([]);
      window.UI.showMessage("Ketik sebuah kata untuk mulai mencari.");
      return;
    }
    suggestTimer = setTimeout(async () => {
      try {
        const params = new URLSearchParams({ q: q.trim(), dir, limit: "6" });
        const data = await request(`/suggest?${params}`);
        window.UI.showSuggestions(data.suggestions || []);
      } catch (error) {
        if (error.name !== "AbortError") console.error("Gagal mengambil saran:", error);
      }
    }, 180);
  });

  document.addEventListener("kamus:submit", async (event) => {
    const { q, dir } = event.detail;
    const query = q.trim();
    if (!query) {
      window.UI.showMessage("Masukkan kata yang ingin dicari.");
      return;
    }
    if (activeController) activeController.abort();
    activeController = new AbortController();
    window.UI.setLoading(true);
    try {
      const params = new URLSearchParams({ q: query, dir });
      const data = await request(`/search?${params}`, activeController.signal);
      window.UI.showEntry(data);
    } catch (error) {
      if (error.name === "AbortError") return;
      if (error.status === 404) {
        window.UI.showMessage(`“${query}” belum ada di kamus. Periksa ejaan atau coba kata lain.`);
      } else {
        console.error("Gagal menghubungi API kamus:", error);
        window.UI.showMessage("Tidak dapat menghubungi server kamus. Pastikan backend sedang berjalan.");
      }
    } finally {
      if (!activeController.signal.aborted) window.UI.setLoading(false);
    }
  });
})();
