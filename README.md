# Kamus Digital Indonesia - Batak Toba

Aplikasi kamus digital dua arah berbasis web dengan performa tinggi menggunakan Red-Black Tree sebagai struktur data utama. Antarmuka memakai HTML, CSS, dan JavaScript murni tanpa framework eksternal.

## Fitur Utama

- **Pencarian dua arah:** Indonesia ke Batak Toba (`id-bt`) dan Batak Toba ke Indonesia (`bt-id`) dengan pencarian exact `O(log n)` pada Red-Black Tree.
- **Detail lema lengkap:** padanan kata, kelas kata, makna per padanan, dan contoh penggunaan dari dataset.
- **Autocomplete dan saran ejaan:** saran awalan saat mengetik, fallback Levenshtein untuk typo, serta saran perbaikan saat kata tidak ditemukan.
- **Arah alternatif:** jika kata tidak ada di arah yang dipilih tetapi tersedia di arah sebaliknya, UI menawarkan tombol untuk langsung mencarinya di arah tersebut.
- **Kata acak:** tombol "Kata acak" mengambil lema acak dari API dan menampilkannya.
- **Salin hasil:** tombol salin menyalin ringkasan lema ke papan klip, dengan status yang diumumkan ke pembaca layar.
- **Tautan mendalam:** kata dan arah tersimpan di URL (`?q=abu&dir=bt-id`), mendukung tombol back/forward browser dan reload.
- **Easter egg budaya:** kata tertentu seperti `tulang`, `palsu`/`mamorso`, dan `hidup`/`mangolu` menampilkan video dan audio dalam modal yang memiliki focus trap, tombol Tutup, dukungan Escape, dan restorasi fokus.
- **Aksesibel dan responsif:** target sentuh minimal 44px, fokus terlihat, kontras WCAG AA, skip link, dukungan `prefers-reduced-motion`, serta statistik kamus di hero.
- **Keamanan dasar:** security header, Content Security Policy tanpa inline script/style, validasi parameter API, dan respons JSON untuk error API.

## Tech Stack

- **Backend:** C++17 dengan `cpp-httplib` sebagai HTTP server dan `nlohmann/json` untuk serialisasi JSON.
- **Core:** Red-Black Tree, parser CSV, dan logika kamus yang diimplementasikan sendiri.
- **Frontend:** HTML5, CSS3, dan Vanilla JavaScript (ES6+), dibagi menjadi `ui.js` (tampilan), `api.js` (jaringan dan state URL), serta `gimmick.js` (sinkronisasi media).
- **Data:** file CSV `data/toba_batak_dengan_keterangan-v2.csv` berisi 9.611 baris (5.188 key Indonesia unik, 5.788 key Batak Toba unik): 1.662 baris kurasi awal, 7.907 baris turunan dari sumber berlisensi GPL-3.0 `msiahaan/kamus_batak`, dan 42 gap fill untuk lema dasar umum. Rincian provenance dan lisensi ada di [data/SOURCES.md](data/SOURCES.md).

## Struktur Direktori

```text
kamus-bahasa-batak-toba/
├── CMakeLists.txt      # Build library core, server, dan tes
├── vercel.json         # Konfigurasi static output dan fungsi Vercel
├── data/               # Dataset CSV kamus
├── api/                # Vercel Functions untuk endpoint /api/*
├── serverless/         # Adapter logika kamus untuk Vercel
├── backend/
│   ├── include/        # Header RBT dan kamus
│   ├── src/            # Implementasi RBT, kamus, parser CSV, dan server
│   ├── tests/          # Tes unit, invariant RBT, parser, dan kamus
│   ├── third_party/    # Header cpp-httplib dan nlohmann/json
│   └── README.md       # Dokumentasi build, API, dan catatan implementasi
├── frontend/
│   ├── index.html      # Markup aplikasi
│   ├── favicon.svg     # Ikon aplikasi
│   ├── assets/         # Media easter egg
│   ├── css/style.css   # Gaya antarmuka
│   └── js/             # ui.js, api.js, gimmick.js
└── README.md
```

## Build dan Jalankan

Jalankan dari root repo. Contoh untuk Windows dengan Visual Studio 2022:

```powershell
cmake -S . -B build -G "Visual Studio 17 2022" -A x64
cmake --build build --config Release
.\build\Release\kamus-server.exe
```

Server default berjalan di `http://127.0.0.1:8080` dan menyajikan folder `frontend/`. Untuk generator, opsi build, environment variable, serta dokumentasi API lengkap, lihat [backend/README.md](backend/README.md).

## Deploy ke Vercel

Repositori ini siap dideploy ke Vercel tanpa konfigurasi dashboard tambahan:

- `vercel.json` menyajikan isi `frontend/` sebagai root situs dan mengatur header keamanan, CSP, serta cache yang sama dengan server C++.
- Fungsi serverless di `api/` memakai logika adapter di `serverless/` dengan dataset CSV yang sama, sehingga endpoint `/api/health`, `/api/stats`, `/api/search`, `/api/suggest`, dan `/api/random` berjalan di domain Vercel.
- Dataset disertakan ke bundle fungsi lewat `functions.includeFiles`; tidak perlu environment variable atau langkah build tambahan.

Push ke branch `main` memicu deploy otomatis. Backend C++ tetap menjadi implementasi referensi untuk pengembangan lokal.

## Tes

```powershell
ctest --test-dir build -C Release --output-on-failure
```

Tes memeriksa invariant Red-Black Tree, penyisipan dan penghapusan node, semantik copy/move, properti ukuran `O(1)`, prefix search, saran typo, pencarian dua arah, validasi skema CSV, dan parsing record multiline.

## API Singkat

| Endpoint | Keterangan |
| --- | --- |
| `GET /api/health` | Status server dan jumlah lema |
| `GET /api/stats` | Statistik total lema, kata Batak, dan kata Indonesia |
| `GET /api/search?q=kata&dir=id-bt` | Pencarian lema dua arah |
| `GET /api/suggest?q=awalan&dir=id-bt&limit=6` | Saran awalan untuk autocomplete |
| `GET /api/random?dir=bt-id` | Lema acak |

## Anggota Tim

- **Rizky:** Dataset & Assets.
- **Nizar:** RBT & Core Engine (C++).
- **Nabil:** Backend API & Static Server.
- **Anin:** Frontend & Visual.
- **Jonas:** Frontend Logic & Sync.
