# Backend API & Static Server

Backend C++17 menggunakan `cpp-httplib`, `nlohmann/json`, parser CSV, dan Red-Black Tree yang dikembangkan di repo ini. Server menyajikan API JSON di bawah `/api/` sekaligus file statis dari folder `frontend/`.

## Kebutuhan

- CMake 3.16 atau lebih baru
- Compiler dengan dukungan C++17
- Windows: Visual Studio 2022 Build Tools (workload **Desktop development with C++**) atau MSYS2/MinGW-w64
- Linux: GCC/G++ dan CMake

## Build dan Jalankan

Jalankan semua perintah dari root repo.

Windows PowerShell dengan Visual Studio 2022:

```powershell
cmake -S . -B build -G "Visual Studio 17 2022" -A x64
cmake --build build --config Release
.\build\Release\kamus-server.exe
```

Windows PowerShell dengan MinGW:

```powershell
cmake -S . -B build-mingw -G "MinGW Makefiles"
cmake --build build-mingw
.\build-mingw\kamus-server.exe
```

Linux:

```sh
cmake -S . -B build
cmake --build build
./build/kamus-server
```

Jika memakai generator berbeda, gunakan folder build berbeda (misalnya `build-mingw` dan `build-vs`) karena CMake menyimpan pilihan generator pada folder build. Build default bertipe Release untuk generator single-config, dan compiler warning diaktifkan (`/W4` pada MSVC, `-Wall -Wextra -Wpedantic` pada GCC/Clang) melalui opsi `KAMUS_ENABLE_WARNINGS`.

Secara default server berjalan di `http://127.0.0.1:8080`, membaca `data/toba_batak_dengan_keterangan-v2.csv`, dan menyajikan `frontend/`.

## Tes

```powershell
ctest --test-dir build -C Release --output-on-failure
```

Di generator Visual Studio, build target tes terlebih dahulu dengan `cmake --build build --config Release`, lalu jalankan CTest. Dataset untuk tes dapat diganti lewat cache CMake `-DKAMUS_DATASET=path/ke/file.csv`.

Dataset mencakup 9.611 baris dengan 5.188 key Indonesia unik dan 5.788 key Batak Toba unik. Provenance, atribusi sumber GPL-3.0, dan catatan gap fill terdokumentasi di [data/SOURCES.md](../data/SOURCES.md).

Cakupan tes:

- invariant Red-Black Tree (urutan BST, parent pointer, akar/sentinel hitam, larangan merah-merah, black-height)
- penyisipan, penghapusan, `remove`, dan pelacakan ukuran `O(1)`, termasuk fuzz dan kasus batas
- semantik copy/move dan copy/move assignment
- prefix search, fallback saran ejaan, dan pencarian dua arah
- validasi skema/kolom/kutip CSV serta parsing record multiline

## Environment Variable

- `KAMUS_HOST` : default `127.0.0.1` (gunakan `0.0.0.0` untuk akses dari perangkat lain)
- `KAMUS_PORT` : default `8080` (harus angka 1-65535)
- `KAMUS_CSV` : path CSV alternatif
- `KAMUS_FRONTEND` : path folder frontend alternatif

## API

Semua respons API memakai `Content-Type: application/json; charset=utf-8` dan `Cache-Control: no-store`. Kesalahan validasi mengembalikan `400`, lema yang tidak ditemukan mengembalikan `404` beserta saran, endpoint API tidak dikenal mengembalikan `404` JSON, dan metode yang tidak didukung pada `/api/*` mengembalikan `405` JSON.

Parameter `q` juga menerima alias `query`, sedangkan `dir` menerima alias `direction`. Arah yang valid adalah `id-bt` (Indonesia ke Batak Toba) dan `bt-id` (Batak Toba ke Indonesia); jika `dir` tidak dikirim, nilai default API adalah `bt-id`.

### `GET /api/health`

```json
{"ok":true,"entries":9611}
```

### `GET /api/stats`

```json
{"ok":true,"entries":9611,"batakKeys":5788,"indoKeys":5188}
```

`entries` adalah jumlah baris kamus, `batakKeys` jumlah key unik untuk pencarian Batak Toba, dan `indoKeys` jumlah key unik untuk pencarian Indonesia.

### `GET /api/search?q=horas&dir=bt-id`

Sukses (`200`):

```json
{
  "key": "horas",
  "translation": "selamat",
  "dir": "bt-id",
  "kelas": "Nomina",
  "kelas_kata": "Nomina",
  "kelasKataList": ["Nomina"],
  "makna": "...",
  "maknaList": ["..."],
  "penggunaan": "...",
  "penggunaanList": ["..."],
  "matches": [
    {
      "no": 123,
      "indonesian": "selamat",
      "toba_batak": "horas",
      "kelas_kata": "Nomina",
      "makna": "...",
      "penggunaan": "..."
    }
  ],
  "contoh": "",
  "artiAlternatif": [],
  "no": 123,
  "nomorBaris": [123]
}
```

`makna`, `penggunaan`, dan `kelas_kata` adalah nilai dari baris pertama yang cocok untuk kompatibilitas konsumen lama. `maknaList`, `penggunaanList`, `kelasKataList`, `matches`, dan `nomorBaris` memuat seluruh baris yang berbagi key yang sama. Frontend memakai `matches` dan daftar tersebut untuk menampilkan padanan, kelas kata, makna, serta penggunaan per padanan.

Gimmick media dipilih dari key atau setiap nilai terjemahan (nilai gabungan dipisahkan titik koma) sehingga aktif untuk pencarian dua arah:

- `tulang` menampilkan video `tulang.mp4` dan audio `tulang.wav`.
- `palsu` atau `mamorso` menampilkan video dan audio reff Mardua Holong.
- `hidup` atau `mangolu` menampilkan video dan audio hidup_jokowi.

Contoh field gimmick pada respons:

```json
"gimmick": {
  "video": "/assets/easter_eggs/gif/mardua_holong.mp4",
  "audio": "/assets/easter_eggs/audio/mardua_holong.wav",
  "keterangan": "Mardua Holong (reff), media untuk kata palsu dan mamorso."
}
```

Tidak ditemukan (`404`):

```json
{
  "error": "Kosakata tidak ditemukan",
  "query": "palsuu",
  "suggestions": ["palsu"],
  "otherDirection": {"dir": "bt-id", "key": "palsu"}
}
```

`suggestions` berisi maksimal 5 kandidat dari fallback typo (Levenshtein) dan awalan terpanjang. `otherDirection` hanya disertakan jika kata yang sama ditemukan di arah sebaliknya. Parameter tidak valid (misalnya `dir` salah atau `q` kosong/lebih dari 200 karakter) mengembalikan `400 {"error":"..."}`.

### `GET /api/suggest?q=ho&dir=bt-id&limit=6`

```json
{"suggestions":["horas"]}
```

`limit` opsional dengan default 6 dan rentang 1-20. Hasil adalah prefix search yang diurutkan berdasarkan key; `q` boleh kosong untuk memperoleh daftar kosong dan dibatasi maksimal 200 karakter. `limit` di luar rentang atau bukan angka mengembalikan `400`.

### `GET /api/random?dir=bt-id`

Mengembalikan satu lema acak dengan bentuk respons yang sama seperti `/api/search` (termasuk `gimmick` bila berlaku). Jika kamus kosong mengembalikan `404 {"error":"Kamus masih kosong"}`.

## Header Keamanan dan Cache

Setiap respons mendapat header berikut:

- `X-Content-Type-Options: nosniff`
- `Referrer-Policy: strict-origin-when-cross-origin`
- `X-Frame-Options: DENY`
- `Permissions-Policy: camera=(), microphone=(), geolocation=()`
- `Content-Security-Policy: default-src 'self'; img-src 'self' data:; media-src 'self'; style-src 'self' https://fonts.googleapis.com; font-src https://fonts.gstatic.com; script-src 'self'; connect-src 'self'; object-src 'none'; base-uri 'none'; form-action 'self'; frame-ancestors 'none'`

File di bawah `/assets/` memakai `Cache-Control: public, max-age=86400`, sedangkan HTML, CSS, dan JS memakai `no-cache` agar pembaruan UI langsung terbaca. CSP tidak mengizinkan inline script maupun inline style, sehingga seluruh gaya frontend berada di `frontend/css/style.css`.

## Catatan Implementasi

Pencarian exact melakukan satu lookup Red-Black Tree (`O(log n)`) dan mengambil indeks baris kamus dari payload node tanpa scan seluruh dataset. Key tree unik; jika dataset mengandung key berulang, node menyimpan semua baris sebagai payload dan menggabungkan makna, penggunaan, serta kelas kata yang berbeda. Pencarian exact memakai pencocokan ternormalisasi (huruf kecil dan spasi dirapikan).

`size()` dilacak sebagai field agar bermakna `O(1)` dan tetap konsisten setelah `remove`, copy, dan move. Penghapusan node mengikuti kasus standar RBT dengan sentinel `nil`, termasuk `transplant` dan `fixDelete`.

Static server melayani `GET /` dan aset di bawah `frontend/`; folder `data/` dan `backend/` tidak diekspos. Logger mencatat metode, path, dan status setiap request ke stdout.
