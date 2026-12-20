# DESIGN.md: Kamus Batak Toba

Design Read: Reading this as: a two-way digital dictionary for Indonesian and Batak Toba speakers and students, in a "pustaha poster editorial" language, dial ENERGY 3 / RHYTHM 3 / MOTION 2.

## Arah

Halaman ini adalah kamus yang tampil seperti poster leksikon hidup, bukan lembar referensi yang rata. Pustaha, naskah kulit kayu Batak Toba yang dilipat seperti akordeon, dipakai sebagai bahasa visual: lipatan besar dipotong di sisi kanan masthead, monogram lipatan muncul di masthead, footer, dan favicon, dan bidang-bidang halaman disusun seperti lembar yang dilipat lalu dibentangkan.

Versi sebelumnya terlalu seragam karena hampir semua isi berada di atas kertas yang sama dengan garis yang sama. Versi ini memecah kebosanan itu dengan ritme bidang yang jelas: pinus gelap di masthead dan kaki, panel pencarian kertas terang yang menumpuk di tepi masthead, pita contoh lema berwarna amber, lembar entri dengan kolom judul pinus gelap dan kolom makna kertas terang, serta panel tidak ditemukan berwarna amber penuh. Tidak ada pola ulos, tidak ada merah anggur, tidak ada kartu bertumpuk tanpa alasan, dan tidak ada bayangan lembut.

## Palet

| Peran | Warna | Alasan |
| --- | --- | --- |
| Dasar gelap | `--pine: #0c3b3f` | Hijau pinus Danau Toba untuk masthead, kolom judul entri, pita contoh, dan footer. |
| Dasar gelap lebih dalam | `--pine-deep: #072a2d` | Latar modal dan bayangan keras agar bidang gelap punya kedalaman tanpa bayangan lembut. |
| Hijau antara | `--pine-mid: #15565b` | Hover tombol gelap dan offset keras panel pencarian. |
| Kertas | `--paper: #f5eedc` | Kertas hangat untuk membaca definisi dalam waktu lama. |
| Kertas terang | `--paper-light: #fbf7ec` | Permukaan panel pencarian, kolom definisi, dan daftar saran. |
| Kertas dalam | `--paper-deep: #e9dec3` | Offset lembar entri dan bidang sekunder. |
| Tinta | `--ink: #17211f` | Teks utama dengan kontras 14,25:1 di atas kertas. |
| Teks redup | `--muted: #46534f` | Metadata tetap terbaca, kontras 6,95:1 di atas kertas dan 6,01:1 di atas kertas dalam. |
| Aksen | `--amber: #e3a532` | Satu aksen panas untuk pita lema, judul kedua, garis fokus di bidang gelap, nomor makna, dan panel tidak ditemukan. Teks di atas amber selalu pinus atau tinta (5,66:1 dan 7,61:1). |
| Teks di bidang gelap | `--on-dark-soft: #d8d3c1` | Metadata dan label di atas pinus, kontras 8,18:1. |

Palet inti terdiri dari dua warna (pinus dan kertas) ditambah satu aksen (amber); tinta, kertas dalam, dan hijau antara adalah turunan dari tiga warna itu.

## Tipografi

- **Fraunces** untuk judul, headword, padanan, nomor besar, dan nama bagian. Bentuknya punya karakter editorial yang tegas dan sedikit nakal, sehingga kamus terasa punya suara sendiri tanpa kehilangan keterbacaan.
- **Newsreader** untuk definisi, makna, label italic, dan teks status. Huruf ini dirancang untuk membaca panjang dan menjaga halaman tetap terasa seperti kamus.
- **Archivo** untuk kontrol, label kolom, metadata, dan teks kecil. Grotesque tegas pada ukuran kecil untuk kontras terhadap serif.
- Tidak ada monospace dekoratif, tidak ada label uppercase dengan tracking ekstrem, dan tidak ada lebih dari tiga keluarga huruf.

## Komposisi

- **Masthead:** bidang pinus penuh dengan lipatan pustaha besar yang dipotong di sisi kanan, judul dua baris "Kamus / Batak Toba" berukuran poster, kicker kecil, lede, dan baris kolofon tiga angka nyata dari `/api/stats` tanpa kartu.
- **Panel pencarian:** lembar kertas terang yang menumpuk ke tepi bawah masthead, berbingkai pinus, bergaris atas amber, dengan offset keras hijau. Di dalamnya ada rute arah bahasa, input besar bergaris bawah, tombol Cari pinus, tombol Kata acak, dan **pita contoh lema** amber berisi empat pasangan nyata (misalnya `makan → mangan`). Pita ini menggantikan deretan tautan polos dan membuat contoh kata menjadi bagian dari identitas.
- **Entri:** lembar dua kolom seperti halaman kamus yang dibuka. Kolom kiri pinus gelap memuat arah, headword besar berwarna kertas, kelas kata, nomor entri, dan tombol salin. Kolom kanan kertas terang memuat padanan, makna bernomor dengan kotak nomor amber, kotak penggunaan bergaris kiri amber, dan contoh. Di layar sempit kedua kolom ditumpuk.
- **Tidak ditemukan:** panel amber penuh berbingkai pinus dengan offset keras pinus, judul besar, saran ejaan, dan tombol pindah arah. Keadaan ini sengaja hangat dan menonjol, bukan pesan kelabu yang tenggelam.
- **Footer:** bidang pinus gelap dengan garis atas amber, monogram, kredit proyek, dan tautan sumber nyata.

## Gerak

Dial MOTION 2 berarti gerak hanya untuk menjelaskan perubahan keadaan:

- Entri masuk dengan geser 8px ke atas selama 240ms dan panel tidak ditemukan selama 220ms, keduanya tanpa mengubah opasitas teks, sehingga kontras tetap AA sepanjang transisi.
- Daftar saran muncul dengan geser 4px dari bawah input selama 140ms, juga tanpa fade teks.
- Modal budaya memudarkan latar gelap 180ms dan mengangkat kartu 8px dengan skala 0,98 ke 1 selama 200ms, tanpa fade pada teks.
- Saat arah ditukar, ikon tukar berputar 240ms dan teks arah langsung berganti.
- Garis pemuatan amber menampilkan sapuan terang bergerak selama pencarian berlangsung.
- Setelah pencarian dari atas halaman, halaman menggulir halus ke area hasil karena komposisi poster menempatkannya di bawah lipatan. Tautan langsung dan pengguna dengan `prefers-reduced-motion` melompat instan ke hasil.

Tidak ada animasi entrance halaman, tidak ada loop dekoratif, dan `prefers-reduced-motion: reduce` mematikan seluruh transisi serta animasi.

## Alasan Keputusan

- **Bidang gelap-terang bergantian:** masthead gelap, panel kertas, pita amber, entri gelap-terang, lalu footer gelap. Ritme ini yang menghilangkan kesan monoton tanpa menambah bagian yang tidak perlu.
- **Lipatan pustaha besar:** mengikat halaman ke tradisi tulis Batak Toba dan memberi jangkar grafis pada masthead.
- **Panel pencarian menumpuk:** pencarian adalah tindakan utama, jadi panelnya secara visual naik ke atas persimpangan masthead dan isi.
- **Offset keras, bukan bayangan lembut:** meniru tumpukan lembar cetak dan memberi energi poster tanpa efek elevasi generik.
- **Pita contoh lema:** memperlihatkan isi kamus yang nyata sejak layar pertama dan membuat contoh kata lebih informatif karena menampilkan padanan.
- **Kolom judul entri gelap:** headword menjadi fokus yang tidak mungkin terlewat, sementara kolom makna tetap terang untuk membaca panjang.
- **Panel tidak ditemukan amber:** keadaan gagal tetap ramah dan jelas, bukan area kosong yang membingungkan.
- **Fraunces, Newsreader, Archivo:** tiga peran jelas, yaitu suara, bacaan, dan kendali.
- **Ikon garis:** digambar sendiri dan hanya untuk aksi dengan padanan visual langsung (kaca pembesar untuk cari, panah dua arah untuk tukar arah, silang untuk hapus, dua lembar untuk salin, jalur acak untuk kata acak). Setiap ikon mendampingi label teks atau tombol bernama aksesibel.
- **Grain kertas halus:** noise SVG 5,5% pada latar kertas meniru serat lembar cetak dan mencegah bidang kertas terasa datar digital, tanpa menurunkan kontras teks.
- **Tanpa tema gelap:** kamus ini alat baca berbasis kertas terang; bidang gelap sudah memberi jangkar visual dan kontras tanpa memaksa seluruh halaman gelap.
- **Copy:** bahasa Indonesia langsung, menyebut apa yang dilakukan kontrol, tanpa istilah pemasaran dan tanpa em dash.

## Aksesibilitas

- Semua pasangan teks diuji dengan script kontras WCAG AA. Teks di atas amber selalu pinus atau tinta.
- Target sentuh minimal 44px pada semua tombol, chip, baris saran, kontrol media, dan tautan footer.
- Fokus terlihat 3px: pinus di atas kertas dan amber, kertas di atas bidang pinus, dan amber di atas modal media.
- Semua kontrol memakai elemen native dengan nama aksesibel; ikon dekoratif `aria-hidden="true"`.
- Input punya label terlihat; status memakai live region; modal budaya punya focus trap, Escape, tombol Tutup, dan pengembalian fokus.
- Motion mengikuti `prefers-reduced-motion`.
