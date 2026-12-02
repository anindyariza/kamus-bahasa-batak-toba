# Backend API & Static Server

Backend C++17 menggunakan `cpp-httplib`, `nlohmann/json`, parser CSV dan Red-Black Tree yang sudah ada di repo.

## Kebutuhan

- CMake 3.16 atau lebih baru
- Compiler C++17
- Windows: Visual Studio 2022 Build Tools (workload **Desktop development with C++**) atau MSYS2/MinGW-w64, serta CMake. Jika menggunakan MinGW, pastikan `g++`, `mingw32-make` dan CMake ada di `PATH`.
- Linux: GCC/G++ dan CMake

## Build dan jalankan (dari root repo)

Windows PowerShell, dengan MinGW:

```powershell
cmake -S . -B build -G "MinGW Makefiles"
cmake --build build
.\build\kamus-server.exe
```

Windows dengan Visual Studio 2022:

```powershell
cmake -S . -B build -G "Visual Studio 17 2022" -A x64
cmake --build build --config Release
.\build\Release\kamus-server.exe
```

Linux:

```sh
cmake -S . -B build
cmake --build build
./build/kamus-server
```

Jalankan CMake dari root repo. Jika anggota tim memakai generator berbeda, gunakan folder build berbeda, misalnya `build-mingw` dan `build-vs`, karena CMake menyimpan pilihan generator pada folder build. Secara default server berjalan di `http://127.0.0.1:8080`, membaca `data/toba_batak_dengan_keterangan-v2.csv`, dan menyajikan file dari folder `frontend/`. Jalankan dari root repo agar path data dan frontend ditemukan.

Untuk menjalankan tes struktur data dan kamus:

```sh
ctest --test-dir build --output-on-failure
```

Di generator Visual Studio, build tests terlebih dahulu dengan `cmake --build build --config Release`, lalu jalankan CTest. Tes memeriksa invariant RBT, prefix search terhadap hasil brute-force dan batasnya, data dengan key duplikat, pencarian dua arah, validasi skema/kolom/kutip CSV, serta parsing record multiline.

Environment variable opsional:

- `KAMUS_HOST` — default `127.0.0.1` (gunakan `0.0.0.0` untuk akses dari perangkat lain)
- `KAMUS_PORT` — default `8080`
- `KAMUS_CSV` — path CSV alternatif
- `KAMUS_FRONTEND` — path folder frontend alternatif

## API

### `GET /api/health`

```json
{"ok":true,"entries":1662}
```

### `GET /api/search?q=horas&dir=bt-id`

Arah `bt-id` mencari kata Batak Toba; `id-bt` mencari kata Indonesia. `dir` default `bt-id`. Parameter `query` juga diterima sebagai alias `q`.

Sukses (`200`), bentuknya langsung cocok untuk `window.UI.showEntry`:

```json
{"key":"horas","translation":"...","kelas":"Nomina","kelas_kata":"Nomina","kelasKataList":["Nomina"],"makna":"...","maknaList":["..."],"penggunaan":"...","penggunaanList":["..."],"matches":[{"no":0,"indonesian":"...","toba_batak":"...","kelas_kata":"Nomina","makna":"...","penggunaan":"..."}],"contoh":"","artiAlternatif":[],"no":0,"nomorBaris":[0]}
```

`makna`, `penggunaan`, dan `kelas_kata` adalah nilai dari baris pertama yang cocok, agar tetap kompatibel dengan konsumen lama. `maknaList`, `penggunaanList`, `kelasKataList`, `matches`, dan `nomorBaris` memuat seluruh baris yang berbagi key yang sama. Frontend saat ini hanya memakai `key`, `translation`, `kelas`, `contoh`, dan `gimmick`.

Gimmick media dipilih berdasarkan key atau setiap nilai terjemahan (nilai gabungan
dipisahkan dengan titik koma) agar aktif untuk pencarian dua arah:

- tulang menampilkan video tulang.mp4 dan audio tulang.wav.
- palsu atau mamorso menampilkan video dan audio reff Mardua Holong.
- hidup atau mangolu menampilkan video dan audio hidup_jokowi.

Di CSV, mamorso tercatat untuk arti bohong; pemicu palsu ditambahkan sebagai
alias sesuai kebutuhan aplikasi. Frontend menampilkan media di modal dan
menyediakan kontrol jika browser menolak autoplay.

Contoh metadata mamorso:
{"key":"mamorso","translation":"bohong","gimmick":{"video":"/assets/easter_eggs/gif/mardua_holong.mp4","audio":"/assets/easter_eggs/audio/mardua_holong.wav","keterangan":"Mardua Holong - reff."}}

Tidak ditemukan: `404 {"error":"Kosakata tidak ditemukan"}`. Parameter tidak valid: `400 {"error":"..."}`.

### `GET /api/suggest?q=ho&dir=bt-id&limit=6`

```json
{"suggestions":["horas"]}
```

`limit` opsional (default 6, rentang 1–20). Hasil prefix diurutkan berdasarkan key. Untuk autocomplete, frontend dapat menggunakan `data.suggestions` saat memanggil `UI.showSuggestions(...)`.

## Catatan implementasi

Pencarian exact melakukan satu lookup Red-Black Tree (`O(log n)`) dan mengambil indeks baris kamus dari payload node tanpa scan seluruh dataset. Key tree unik; jika dataset mengandung key berulang, node menyimpan semua baris sebagai payload dan menggabungkan makna/terjemahan yang berbeda. Untuk API saat ini, key Batak dengan beberapa sense menampilkan sense gabungan, dan satu arti Indonesia yang mengarah ke beberapa kata Batak menampilkan kata-kata tersebut dipisahkan `;`.

Target CTest menjalankan pemeriksaan invariant tree (urutan BST, parent pointer, root/sentinel hitam, larangan merah-merah, black-height) dan tes kamus/prefix.

Static server melayani `GET /` dan aset di bawah `frontend/`; folder data/backend tidak diekspos.
