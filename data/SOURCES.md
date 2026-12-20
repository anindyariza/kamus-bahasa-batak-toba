# Sumber dan Lisensi Dataset

Dataset utama: `data/toba_batak_dengan_keterangan-v2.csv`
Skema: `no,indonesian,toba_batak,kelas_kata,makna,penggunaan` (UTF-8 BOM, 6 kolom).

## Komposisi Saat Ini

| Asal baris | Jumlah | Keterangan |
| --- | ---: | --- |
| Kurasi awal proyek | 1.662 | Disimpan apa adanya di `data/sources/curated_baseline_1662.csv`, termasuk pasangan duplikat kurasi `(teramat, mansai)`. |
| Pengayaan lema sumber | 7.907 | Diekstrak dari definisi `msiahaan/kamus_batak`; `kelas_kata` diisi `Lema` karena sumber tidak memberi kelas kata. |
| Gap fill terverifikasi | 42 | Lema dasar yang tidak memiliki entri kepala di cuplikan sumber, dengan catatan contoh yang mengutip sumber bila tersedia. |
| **Total** | **9.611** | 5.188 key Indonesia unik dan 5.788 key Batak Toba unik. |

Dataset dibangun ulang secara deterministik dengan:

```powershell
python scripts/build_dataset.py
```

## Sumber Pengayaan

- Repositori: <https://github.com/msiahaan/kamus_batak>
- Lisensi: GNU General Public License versi 3.0 (GPL-3.0)
- Commit yang dipakai: `31100fd3078e27a56deaaf5db469cd4a00c3f50e` (branch `main`)
- Salinan teks sumber yang dipakai: `data/sources/msiahaan_kamus_batak_entries.txt`
- Salinan lisensi: `data/licenses/GPL-3.0.txt`

Entri sumber hanya dipakai sebagai sumber lema Batak Toba dan definisi bahasa Indonesia. Ekstraksi mengambil klausa utama definisi, menolak bentuk turunan Batak dan kunci rusak, lalu menormalkan ejaan lama tertentu. Kolom `makna` berisi kutipan definisi sumber yang dipadatkan, dan `penggunaan` berisi kutipan `P.B.:` (peribahasa/contoh) bila tersedia. Baris yang berasal dari sumber GPL-3.0 tetap mengikuti ketentuan GPL-3.0.

## Gap Fill

Gap fill adalah lema dasar umum yang tidak memiliki entri kepala atau padanan lengkap pada cuplikan sumber, misalnya `air`, `makan`, `minum`, `tidur`, `kucing`, `tiga`, `delapan`, `sepuluh`, `putih`, `hitam`, `matahari`, `pohon`, `anak`, `adik`, `guru`, `buku`, `apa`, `siapa`, `tahu`, `dia`, `jangan`, `belum`, `dengar`, `berkata`, `baca`, `tetangga`, `toko`, `rumput`, `waktu`, `sekarang`, `minggu`, `belajar`, `mengajar`, `petang`, `sore`, `malam`, `pagi`, dan `siang`. Setiap gap fill mencantumkan dasar padanannya pada kolom `makna` atau `penggunaan`; bila bentuk hanya muncul di dalam contoh sumber, hal itu dinyatakan terus terang.

## Catatan Kualitas

- Baris kurasi (1.662) tidak diubah dan dipertahankan lebih dahulu.
- Tidak ada baris yang disalin dari sumber tanpa lisensi.
- Kunci arah Indonesia ke Batak Toba untuk `mamorso` tidak dibuat; `paman` hanya berpadanan dengan `tulang` sesuai kontrak pengujian.
- Setiap baris memiliki kolom wajib `no`, `indonesian`, `toba_batak`, dan `kelas_kata` yang terisi. `makna` terisi pada semua baris; `penggunaan` boleh kosong bila sumber tidak mencatat peribahasa/contoh.
- Lema yang sama dapat memiliki beberapa padanan Batak Toba (satu baris per pasangan) dan beberapa padanan Indonesia.
