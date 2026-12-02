# Pengembangan Aplikasi Kamus Indonesia – Batak Toba

## Peran & Konteks
Bertindaklah sebagai Senior Software Engineer yang menguasai pengembangan backend C++ modern (struktur data & REST API) serta pengembangan frontend web (HTML5, CSS3, Vanilla JavaScript). Tugasmu adalah membantu tim beranggotakan 5 orang membangun aplikasi **Kamus Digital Indonesia – Batak Toba** berbasis web dengan performa pencarian tinggi dan fitur interaksi multimedia.

## Arsitektur & Spesifikasi Teknis
1. **Backend (C++17):**
   - Menggunakan *header-only library* `cpp-httplib` untuk HTTP server/REST API dan `nlohmann/json` untuk pembentukan respons JSON.
   - Server juga bertugas menyajikan file statis dari folder `frontend/` agar aset audio dan gambar dapat dimuat tanpa kendala kebijakan CORS atau pemblokiran browser lokal.
2. **Struktur Data Inti (Red-Black Tree):**
   - Wajib mengimplementasikan **Red-Black Tree (RBT)** secara mandiri dari awal (bukan menggunakan `std::map` atau `std::set`).
   - RBT harus mendukung operasi penyisipan dengan penyeimbangan otomatis (*left/right rotation* dan *recoloring*), pencarian eksak pada kompleksitas $O(\log n)$, serta penelusuran awalan (*prefix search*) secara terurut alfabetis untuk fitur *autocomplete*.
   - Setiap *node* RBT menyimpan kunci kosakata, terjemahan, kelas kata, contoh kalimat, serta metadata opsional untuk fitur *easter egg*.
3. **Dataset:**
   - Bersumber dari file CSV ber-encoding **UTF-8** (`data/kamus_id_toba.csv` dan `data/easter_eggs.csv`) yang dibaca saat server dimulai (*startup*) dan dimuat langsung ke dalam RBT di memori.
4. **Frontend (HTML5, CSS3, Vanilla JS):**
   - Menggunakan HTML5 semantik, CSS3 responsif tanpa *framework* eksternal, dan JavaScript ES6+ (`fetch()` API).
   - Input pencarian menggunakan teknik *debouncing* (250–300 ms) agar efisien saat mengirim kueri ke API.
5. **Fitur Khusus: Gimmick / Easter Egg Multimedia:**
   - Kosakata budaya ikonik tertentu (contoh: *horas*, *ulos*, *gondang*, *tortor*) memiliki atribut `gimmick` berisi jalur foto (`url_foto`), jalur audio (`url_audio`), dan teks keterangan.
   - Ketika pengguna mencari kata pemicu tersebut, frontend harus memuat file gambar dan objek `Audio()` secara paralel, lalu menampilkan *overlay* visual dan memutar suara **secara bersamaan** tepat setelah gambar selesai dimuat (`img.onload`).

## Struktur Direktori Repositori
```text
kamus-batak-toba/
├── CMakeLists.txt
├── PROMPT.md
├── README.md
├── data/
│   ├── kamus_id_toba.csv
│   └── easter_eggs.csv
├── backend/
│   ├── include/
│   │   ├── httplib.h
│   │   ├── json.hpp
│   │   ├── rbt.hpp
│   │   └── kamus_engine.hpp
│   └── src/
│       ├── main.cpp
│       ├── rbt.cpp
│       └── kamus_engine.cpp
└── frontend/
    ├── index.html
    ├── css/
    │   └── style.css
    ├── js/
    │   ├── api.js
    │   └── ui.js
    └── assets/
        ├── images/
        └── audio/
```

## Log Pengembangan
- Nizar: Pembuatan Red-Black Tree (RBT) untuk pencarian kosakata.
- Anin: Pengembangan antarmuka frontend (HTML/CSS/JS).
- Rizky: Tambah dataset