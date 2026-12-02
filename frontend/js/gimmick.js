// Memutar media easter egg yang dikirim bersama hasil pencarian API.
(() => {
  let generation = 0;
  const video = document.getElementById("g-video");
  const audio = document.getElementById("g-audio");

  function stopAudio() {
    audio.pause();
    audio.currentTime = 0;
    audio.hidden = true;
  }

  function stopVideo() {
    video.pause();
    video.currentTime = 0;
    video.muted = false;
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

    try {
      const shown = await window.UI.openGimmick({
        foto,
        video: videoUrl,
        keterangan: gimmick.keterangan || gimmick.deskripsi || entry.key,
      });
      if (!shown || run !== generation) {
        stopAudio();
        stopVideo();
        return;
      }
      if (videoUrl) {
        // Play the video silently so the separate WAV stays in sync as audio.
        video.muted = true;
        await video.play();
      }
      if (audioUrl) await audio.play();
    } catch (error) {
      // Browser may reject autoplay; visible media controls remain available.
      if (error.name !== "NotAllowedError") {
        console.error("Gagal memuat media gimmick:", error);
      }
    }
  });

  document.addEventListener("kamus:gimmick-close", () => {
    generation++;
    stopAudio();
    stopVideo();
  });
})();
