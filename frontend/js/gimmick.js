// Memutar media easter egg yang dikirim bersama hasil pencarian API.
(() => {
  let generation = 0;
  const video = document.getElementById("g-video");
  const audio = document.getElementById("g-audio");
  if (!video || !audio) return;

  function stopAudio() {
    audio.pause();
    try {
      audio.currentTime = 0;
    } catch (error) {
      /* audio belum punya sumber */
    }
    audio.hidden = true;
  }

  function stopVideo() {
    video.pause();
    try {
      video.currentTime = 0;
    } catch (error) {
      /* video belum punya sumber */
    }
    video.muted = false;
  }

  async function playSafely(media, label, run) {
    try {
      await media.play();
    } catch (error) {
      // Browser bisa menolak autoplay; kontrol media tetap terlihat.
      if (error.name !== "NotAllowedError" && run === generation) {
        console.error(`Gagal memutar ${label}:`, error);
      }
    }
  }

  document.addEventListener("kamus:entry", async (event) => {
    const entry = event.detail && event.detail.entry;
    const gimmick = entry && entry.gimmick;
    const foto = gimmick && (gimmick.foto || gimmick.url_foto);
    const videoUrl = gimmick && (gimmick.video || gimmick.url_video);
    const audioUrl = gimmick && (gimmick.audio || gimmick.url_audio);

    if (!foto && !videoUrl) {
      generation++;
      stopAudio();
      stopVideo();
      window.UI.closeGimmick();
      return;
    }

    const run = ++generation;
    stopAudio();
    stopVideo();

    if (audioUrl) {
      audio.src = audioUrl;
      audio.hidden = false;
      audio.load();
    }

    let shown = false;
    try {
      shown = await window.UI.openGimmick({
        foto,
        video: videoUrl,
        keterangan: gimmick.keterangan || gimmick.deskripsi || entry.key,
      });
    } catch (error) {
      if (run === generation) {
        console.error("Gagal memuat media gimmick:", error);
        stopAudio();
        stopVideo();
      }
      return;
    }

    // Jika sudah ada pencarian baru atau modal ditutup, jangan ganggu media baru.
    if (run !== generation) return;
    if (!shown) {
      stopAudio();
      stopVideo();
      return;
    }

    if (videoUrl) {
      // Video diputar tanpa suara; audio WAV terpisah menjadi sumber suara.
      video.muted = true;
      await playSafely(video, "video", run);
    }
    if (run !== generation) return;
    if (audioUrl) await playSafely(audio, "audio", run);
  });

  document.addEventListener("kamus:gimmick-close", () => {
    generation++;
    stopAudio();
    stopVideo();
  });
})();
