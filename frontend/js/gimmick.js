// Memutar media easter egg yang dikirim bersama hasil pencarian API.
(() => {
  let activeAudio = null;
  let generation = 0;

  function stopAudio() {
    if (!activeAudio) return;
    activeAudio.pause();
    activeAudio.currentTime = 0;
    activeAudio = null;
  }

  document.addEventListener("kamus:entry", async (event) => {
    const entry = event.detail && event.detail.entry;
    const gimmick = entry && entry.gimmick;
    const foto = gimmick && (gimmick.foto || gimmick.url_foto);
    const audioUrl = gimmick && (gimmick.audio || gimmick.url_audio);
    if (!foto || !audioUrl) return;

    const run = ++generation;
    stopAudio();

    // Mulai memuat gambar dan audio bersamaan. UI.openGimmick selesai setelah
    // gambar tampil, lalu audio mulai diputar.
    const audio = new Audio(audioUrl);
    audio.preload = "auto";
    activeAudio = audio;

    try {
      const shown = await window.UI.openGimmick({
        foto,
        keterangan: gimmick.keterangan || gimmick.deskripsi || entry.key,
      });
      if (!shown || run !== generation || activeAudio !== audio) {
        if (activeAudio === audio) stopAudio();
        return;
      }
      await audio.play();
    } catch (error) {
      // Browser dapat menolak autoplay; modal gambar tetap bisa digunakan.
      if (error.name !== "NotAllowedError") {
        console.error("Gagal memuat media gimmick:", error);
      }
    }
  });

  document.addEventListener("kamus:gimmick-close", () => {
    generation++;
    stopAudio();
  });
})();
