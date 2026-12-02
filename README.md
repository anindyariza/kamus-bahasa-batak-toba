# Kamus Digital Indonesia – Batak Toba

Aplikasi kamus digital berbasis web dengan performa tinggi menggunakan Red-Black Tree sebagai struktur data utama.

## Fitur Utama
- **Pencarian Cepat:** Pencarian kosakata berbasis Red-Black Tree ($O(\log n)$).
- **Autocomplete:** Fitur pencarian awalan (*prefix search*) untuk hasil yang lebih relevan.
- **Interaksi Multimedia:** Fitur *easter egg* untuk kosakata budaya tertentu (gambar & audio).
- **Responsif:** Antarmuka bersih tanpa *framework* eksternal.

## Tech Stack
- **Backend:** C++17 (`cpp-httplib`, `nlohmann/json`).
- **Core:** Red-Black Tree (implementasi mandiri).
- **Frontend:** HTML5, CSS3, Vanilla JavaScript (ES6+).
- **Data:** CSV processing untuk kamus dan metadata.

## Struktur Direktori
```text
kamus-batak-toba/
├── data/               # File dataset (.csv)
├── backend/            # HTTP server & logika RBT
│   ├── include/        # Header files (.hpp)
│   └── src/            # Implementasi C++ (.cpp)
├── frontend/           # UI/UX & logic JS
│   ├── assets/         # Gambar & audio
│   ├── css/            # Style
│   └── js/             # API integration
└── README.md
```

## Anggota Tim
- **Rizky:** Dataset & Assets.
- **Nizar:** RBT & Core Engine (C++).
- **Nabil:** Backend API & Static Server.
- **Anin:** Frontend & Visual.
- **Jonas:** Frontend Logic & Sync.
