#!/usr/bin/env python3
"""Bangun ulang dataset kamus dari baseline terkurasi + sumber msiahaan/kamus_batak.

Keluaran: data/toba_batak_dengan_keterangan-v2.csv (UTF-8 BOM, header 6 kolom).

Sumber:
- data/sources/curated_baseline_1662.csv (dipertahankan apa adanya)
- data/sources/msiahaan_kamus_batak_entries.txt (GPL-3.0, commit 31100fd)
- GAP_FILLS di bawah ini untuk lema dasar yang tidak memiliki entri kepala di sumber.

Jalankan:
    python scripts/build_dataset.py
"""

from __future__ import annotations

import argparse
import csv
import re
from collections import Counter, defaultdict
from difflib import SequenceMatcher
from pathlib import Path

ROOT = Path(__file__).resolve().parent.parent
DEFAULT_CURATED = ROOT / "data" / "sources" / "curated_baseline_1662.csv"
DEFAULT_SOURCE = ROOT / "data" / "sources" / "msiahaan_kamus_batak_entries.txt"
DEFAULT_OUTPUT = ROOT / "data" / "toba_batak_dengan_keterangan-v2.csv"

COLUMNS = ["no", "indonesian", "toba_batak", "kelas_kata", "makna", "penggunaan"]

# ---------------------------------------------------------------------------
# Pem Bersih Sumber
# ---------------------------------------------------------------------------

INLINE_PAT = re.compile(
    r"(?<![IVX])(?<=[.!?])\s+(?=[A-Z][a-z][A-Za-z'\-]*(?:\s+[a-z][A-Za-z'\-]+){0,2}\s*(?:,|=\s))"
)
LINE_START_PAT = re.compile(
    r"^[A-Z][A-Za-z'\-]{1,}(?:\s+[a-z][A-Za-z'\-]+){0,2}(?:\s*\([^)]*\))?\s*(?:,|=\s|[IVX]+[.,]\s)"
)
MARKER_PREFIXES = (
    "p.b",
    "msl",
    "bdk",
    "lih",
    "=",
    "idem",
    "juga",
    "sebenarnya",
    "yaitu",
    "yakni",
    "misalnya",
    "umpamanya",
    "contoh",
    "sej",
    "sejenis",
)
CROSSREF_MARKERS = (
    " msl ",
    " bdk ",
    " lih ",
    " p.b",
    " idem",
    " sebenarnya",
    " yaitu",
    " yakni",
    " misalnya",
    " umpamanya",
    " sej ",
)
BATAK_PREFIXES = ("mang", "mar", "mam", "man", "ma", "pa", "par", "di", "tar", "si", "na", "ha", "sa")

# Hanya kata fungsi dan penanda klausa yang tidak boleh menjadi kunci frasa.
# Kata benda/verba umum tetap boleh menjadi kunci satu kata (mis. rumah, minum).
STOP_SINGLE = {
    "yang", "dan", "atau", "di", "ke", "dari", "untuk", "dengan", "pada", "dalam",
    "oleh", "karena", "agar", "supaya", "bila", "kalau", "saat", "waktu", "itu", "ini",
    "adalah", "ialah", "akan", "sudah", "telah", "bisa", "dapat", "lebih", "sangat",
    "juga", "hanya", "masih", "belum", "tidak", "bukan", "semua", "lain", "sama",
    "seperti", "sebagai", "secara", "suatu", "sebuah", "para", "sang", "si", "msl",
    "bdk", "lih", "p.b", "idem", "yaitu", "yakni", "misalnya", "umpamanya", "contoh",
    "sej", "sejenis", "kata", "nama", "mengenai", "terhadap", "kepada", "bagi", "buat",
    "sampai", "hingga", "bagai", "tanpa", "sambil", "serta", "lalu", "kemudian", "sedang",
    "harus", "mau", "ingin", "hendak", "boleh", "perlu", "merupakan", "termasuk",
    "terutama", "biasanya", "sering", "jarang", "kadang", "selalu", "saja", "pun", "lagi",
    "pula", "maupun", "tetapi", "tapi", "namun", "melainkan", "sebab", "jika", "apabila",
    "ketika", "sewaktu", "setelah", "sebelum", "meskipun", "walaupun", "biarpun",
    "asalkan", "seolah", "seakan", "hampir", "paling", "amat", "terlalu", "agak", "kurang",
    "sekali", "disebut", "berarti", "salah", "cukup", "apa", "dijawab", "mengucapkan",
    "seorang", "seseorang", "sesuatu", "hal", "keadaan", "cara", "perbuatan", "pekerjaan",
    "perasaan", "tersebut", "demikian", "begitu", "begini", "bersama", "beserta", "menuju",
    "menjelang", "berdasarkan", "menurut", "melalui", "lewat", "kecuali", "selain",
    "setiap", "tiap", "masing-masing", "beberapa", "sebagian", "segala", "suka", "wajib",
    "mungkin", "pasti", "tentu", "pernah", "baru", "lama", "mulai", "berhenti", "selesai",
    "habis", "sejak", "sesudah", "sebelumnya", "manakala", "kelak", "nanti", "sekarang",
}

# Kata yang sah menjadi lema tunggal meskipun juga sering muncul sebagai kata
# fungsi di definisi. Parser kepala entri tetap memakai STOP_SINGLE di atas.
VALID_SINGLE_KEYS = {
    "itu", "ini", "akan", "sudah", "bisa", "dapat", "lebih", "masih", "belum", "tidak",
    "bukan", "semua", "sama", "kata", "nama", "ingin", "mau", "harus", "boleh", "suka",
    "apa", "siapa", "kapan", "bagaimana", "mengapa", "kenapa", "berapa", "baru", "lama",
    "sekarang", "ya", "punya", "mungkin", "pasti", "tentu", "pernah", "selesai", "habis",
    "mulai", "berhenti", "wajib", "perlu",
}
KEY_STOP_SINGLE = STOP_SINGLE - VALID_SINGLE_KEYS
# Bentuk Batak yang muncul sebagai kutipan/sinonim di definisi sumber dan tidak
# boleh menjadi kunci bahasa Indonesia.
BATAK_CONTENT = {
    "boru", "tondi", "ogung", "soarana", "hian", "hianhiani", "panonggahi",
    "monggihonggik", "sitomu", "hommbar", "jimbai", "bungkem", "datu", "begu",
    "bataraguru", "ulos", "parbaringin", "pangulubalang", "sibaso",
}
# Ejaan lama/typo sumber yang dinormalkan ke ejaan baku Indonesia.
KEY_FIXES = {
    "cacad": "cacat",
    "ceritera": "cerita",
    "berobah": "berubah",
    "sisilah": "silsilah",
    "perkussi": "perkusi",
    "bericara": "berbicara",
}
# Frasa rusak dari sumber (tanpa spasi/huruf hilang) yang tidak layak ditampilkan.
BAD_DERIVED_KEYS = {
    "sakirakira",
    "menikamdengan lembing",
}
HYPHEN_PREFIX = re.compile(
    r"(?<![a-z-])((?:meng|meny|mem|men|mang|mam|man|mar|me|ber|ter|di|ke|se|pe|per|par|pa|na|ma|si|ha|sa|tar|hu|mu|mo|su))-([a-z])"
)
# Kata penanda/partikel Batak yang tidak boleh muncul dalam kunci frasa Indonesia.
BATAK_MARKERS = {
    "na", "ni", "tu", "do", "so", "pe", "ma", "be", "dope", "nang", "anggo", "holan",
    "sian", "hian", "molo", "muda", "sude", "luhut", "ganup", "tung", "unang", "ndang",
    "dang", "indang", "boi", "ingkon", "naeng", "nunga", "saonari", "songon", "songoni",
    "songonon", "aha", "ise", "piga", "boha", "beha", "tingki", "dison", "disi", "didia",
    "alai", "manang", "hape", "paima", "duru", "adia", "marnida", "manang", "i",
}
MULTI_BAN = STOP_SINGLE | {
    "sebagai", "seperti", "sama", "lebih", "paling", "sangat", "agak", "cukup", "hanya",
    "juga", "pula", "lagi", "bahkan", "malah", "justru", "memang", "barangkali",
    "kira-kira", "sehingga", "maka", "jadi", "atau", "dan", "serta", "tetapi", "tapi",
    "namun", "melainkan", "sedangkan", "padahal", "walaupun", "meskipun", "biarpun",
    "sekalipun", "seolah", "seakan", "sebab", "karena", "jika", "bila", "kalau", "apabila",
    "manakala", "ketika", "waktu", "saat", "sewaktu", "setelah", "sesudah", "sebelum",
    "hingga", "sampai", "supaya", "agar", "asalkan", "bahwa", "yang", "ini", "itu",
    "tersebut", "tadi", "nanti", "sekarang", "kelak", "begitu", "begini", "demikian",
    "seperti", "sebagaimana", "yaitu", "yakni", "ialah", "adalah", "merupakan", "termasuk",
    "kecuali", "selain", "berdasarkan", "menurut", "melalui", "lewat", "secara", "dengan",
    "tanpa", "bersama", "beserta", "menuju", "menjelang", "mengenai", "terhadap", "kepada",
    "pada", "bagi", "untuk", "buat", "guna", "demi", "oleh", "dari", "sejak", "sampai",
    "hingga", "saking", "daripada", "dalam", "antara", "keluar", "masuk", "naik", "turun",
    "atas", "bawah", "depan", "belakang", "samping", "sebelah", "sekitar", "sekeliling",
    "sepanjang", "seluruh", "semua", "setiap", "tiap", "tiap-tiap", "masing-masing",
    "beberapa", "banyak", "sedikit", "sebagian", "segala", "apa", "siapa", "mana", "kapan",
    "bagaimana", "mengapa", "kenapa", "berapa", "dipakai", "digunakan", "berarti", "disebut",
    "aku", "saya", "kamu", "engkau", "kau", "dia", "ia", "kami", "kita", "mereka", "beliau",
    "kesana", "kesini", "kemari", "kesitu", "sini", "situ", "sana", "hai", "ompung", "ananda",
    "seorang", "seseorang", "sesuatu", "para", "sang", "si", "pun", "saja", "lagi", "kembali",
}
MULTI_BAN |= BATAK_MARKERS

# Kata serapan/umum Indonesia yang kebetulan sama dengan kepala entri Batak.
COMMON_INDO = {
    "mata", "anak", "rumah", "air", "api", "abu", "batu", "kayu", "tanah", "hati",
    "tangan", "kaki", "kepala", "bulan", "bintang", "hujan", "angin", "laut", "sungai",
    "gunung", "hutan", "jalan", "pasar", "sekolah", "guru", "ayah", "ibu", "kakak",
    "adik", "teman", "sahabat", "kawan", "orang", "laki", "perempuan", "besar", "kecil",
    "baik", "jahat", "cantik", "indah", "bagus", "jelek", "merah", "putih", "hitam",
    "biru", "hijau", "kuning", "dingin", "panas", "baru", "tua", "muda", "jauh", "dekat",
    "tinggi", "rendah", "panjang", "pendek", "berat", "ringan", "cepat", "lambat", "enak",
    "pahit", "manis", "asam", "asin", "harum", "busuk", "kuat", "lemah", "kasar",
    "halus", "lembut", "kaku", "licin", "tajam", "tumpul", "terang", "gelap", "bersih",
    "kotor", "penuh", "kosong", "lapang", "sempit", "tebal", "tipis", "kaya", "miskin",
    "sakit", "sehat", "hidup", "mati", "makan", "minum", "tidur", "pergi", "datang",
    "pulang", "naik", "turun", "duduk", "berdiri", "melihat", "mendengar", "berbicara",
    "berkata", "memberi", "mengambil", "membawa", "membeli", "menjual", "membuka",
    "menutup", "mulai", "berhenti", "berjalan", "berlari", "bekerja", "bermain", "belajar",
    "mengajar", "tahu", "tidak", "ya", "apa", "siapa", "kapan", "bagaimana", "mengapa",
    "dimana", "satu", "dua", "tiga", "empat", "lima", "enam", "tujuh", "delapan",
    "sembilan", "sepuluh", "seratus", "seribu", "hari", "malam", "pagi", "siang", "sore",
    "tahun", "waktu", "tempat", "nama", "warna", "suara", "burung", "ikan", "ayam",
    "anjing", "kucing", "babi", "kambing", "lembu", "kerbau", "kuda", "pohon", "bunga",
    "buah", "daun", "akar", "batang", "matahari", "langit", "bumi", "dunia", "negeri",
    "kampung", "kota", "desa", "pintu", "jendela", "lantai", "atap", "dapur", "sumur",
    "sawah", "ladang", "padi", "jagung", "ubi", "kelapa", "pisang", "mangga", "jeruk",
    "sayur", "daging", "telur", "garam", "gula", "madu", "kopi", "teh", "susu", "nasi",
    "makanan", "minuman", "pakaian", "kain", "baju", "celana", "topi", "sepatu", "uang",
    "emas", "perak", "besi", "tembaga", "kertas", "buku", "surat", "pena", "pisau",
    "parang", "kapak", "tali", "jarum", "obat", "penyakit", "luka", "darah", "tulang",
    "kulit", "rambut", "gigi", "lidah", "hidung", "telinga", "leher", "bahu", "dada",
    "perut", "punggung", "pinggang", "lutut", "jari", "kuku", "otak", "jantung", "paru",
    "tikus", "ular", "katak", "kodok", "semut", "lebah", "lalat", "nyamuk", "kupu-kupu",
    "cacing", "siput", "kerang", "udang", "kepiting", "harimau", "singa", "gajah", "kera",
    "monyet", "rusa", "kancil", "kelinci", "badak", "buaya", "penyu", "kura-kura",
    "banteng", "sapi", "domba", "itik", "bebek", "unggas", "paman", "bibi", "nenek",
    "kakek", "saudara", "suami", "istri", "isteri", "janda", "duda", "bayi", "remaja",
    "dewasa", "lelaki", "wanita", "pria", "manusia", "raja", "ratu", "kepala desa",
    "kampung", "hutan", "pantai", "danau", "pulau", "jembatan", "kapal", "perahu",
    "sepeda", "motor", "mobil", "kereta", "pesawat", "telepon", "radio", "lampu", "api",
}

ALLOW_DERIVED = {
    "mangga", "manggis", "mangsa", "manggala", "mangkubumi", "mangkuk", "mangkok", "mangkir",
    "mangkel", "marah", "marak", "maret", "marga", "margin", "markas", "martil", "marmer",
    "mars", "marinir", "mari", "maritim", "marmut", "martabak", "marun", "maraton",
    "mamalia", "mamak", "mampir", "mampu", "manis", "manusia", "manusiawi", "mantap",
    "mandi", "makan", "malam", "malu", "mancing", "manja", "manjur", "mantri", "mantel",
    "manfaat", "mawar", "masak", "masam", "masalah", "masih", "mata", "mati", "maaf",
    "mahal", "maju", "manik", "manikam", "manisan", "mentah", "mandiri", "mandat",
    "mandor", "mandul", "mantan", "mantik", "manual", "manuver", "manajemen", "manajer",
    "manipulasi", "manset", "mansion", "marmut", "marhaen", "marinir",
}
FALLBACK_SKIP = {
    "kata", "seruan", "sebutan", "istilah", "panggilan", "nama", "bunyi", "suara", "tanda",
    "arti", "maksud", "keadaan", "cara", "perbuatan", "pekerjaan", "perasaan", "merasa",
    "menjadi", "mempunyai", "punya", "memakai", "pakai", "masuk", "keluar", "naik", "turun",
    "hidup", "mati", "besar", "kecil", "baik", "buruk", "benar", "salah", "sama", "lain",
    "baru", "lama", "banyak", "sedikit", "sangat", "lebih", "paling", "hanya", "juga",
    "masih", "belum", "telah", "sedang", "akan", "boleh", "dapat", "wajib", "mungkin",
    "pasti", "sering", "jarang", "selalu", "kadang", "kembali", "pulang", "datang", "pergi",
    "berjalan", "berdiri", "duduk", "tidur", "bangun", "bekerja", "bermain", "belajar",
    "mengajar", "makan", "minum", "menaruh", "membuat", "melakukan", "mengambil", "memberi",
    "mengatakan", "berkata", "melihat", "mendengar", "menyebabkan", "menderita", "terjadi",
    "berada", "berasal", "dipakai", "digunakan", "berarti", "disebut", "yaitu", "yakni",
    "adalah", "ialah", "sebagai", "seperti", "orang", "barang", "sesuatu", "hal", "tempat",
    "jenis", "macam", "warna", "bentuk", "bagian", "alat", "tanaman", "pohon", "burung",
    "ikan", "binatang", "hewan", "makanan", "minuman", "pakaian", "rumah", "anak", "laki",
    "perempuan", "perlu", "ingin", "suka", "mau", "harus", "bisa", "tidak", "bukan",
    "jangan", "semua", "setiap", "tiap", "beberapa", "sebagian", "segala", "sebuah", "suatu",
    "para", "sang", "si", "ia", "dia", "aku", "kamu", "kami", "kita", "mereka", "engkau",
    "kau", "beliau", "ini", "itu", "sini", "situ", "sana", "mana", "apa", "siapa", "kapan",
    "bagaimana", "mengapa", "kenapa", "berapa", "ya", "ah", "oh", "eh", "wah", "aduh", "hai",
    "halo", "selamat", "terima", "kasih", "mohon", "maaf", "tolong", "silakan", "silahkan",
    "mari", "ayo", "biar", "biarkan", "janganlah", "hendak", "hendaknya", "sebaiknya",
    "seharusnya", "sebenarnya", "sesungguhnya", "tentu", "tentunya", "barangkali", "kiranya",
    "semoga", "mudah-mudahan", "menurut", "berdasarkan", "misalnya", "umpamanya", "contoh",
    "sej", "sejenis", "bdk", "msl", "lih", "p.b", "idem",
}

# Lema dasar yang tidak memiliki entri kepala di sumber, atau bentuk yang
# perlu ditegaskan. Semua padanan di bawah ini konsisten dengan contoh yang
# dikutip dari sumber atau merupakan bentuk pinjaman yang lazim.
GAP_FILLS = [
    {
        "indonesian": "air",
        "toba_batak": "aek",
        "kelas_kata": "Nomina",
        "makna": "Air; zat cair bening yang biasa diminum. Bentuk turunan maraek berarti berair atau basah.",
        "penggunaan": "Contoh sumber: aek tabar, air tawar yang langsung datang dari sumbernya di hutan.",
    },
    {
        "indonesian": "makan",
        "toba_batak": "mangan",
        "kelas_kata": "Verba",
        "makna": "Makan; memasukkan makanan ke dalam mulut lalu menelannya. Sumber juga mencatat bentuk allang dan pangan.",
        "penggunaan": "Contoh sumber: mangan minum, makan dan minum.",
    },
    {
        "indonesian": "makanan",
        "toba_batak": "sipanganon",
        "kelas_kata": "Nomina",
        "makna": "Makanan; segala sesuatu yang dimakan. Sumber mencatat sipanganon pada lema pangan.",
        "penggunaan": "Contoh sumber: sipanganon, makanan; papangan, cara makan.",
    },
    {
        "indonesian": "minuman",
        "toba_batak": "inumon",
        "kelas_kata": "Nomina",
        "makna": "Minuman; sesuatu yang diminum. Sumber mencatat inumon pada lema inum.",
        "penggunaan": "Contoh sumber: inumon, minuman; siinumon, dapat diminum.",
    },
    {
        "indonesian": "tidur",
        "toba_batak": "modom",
        "kelas_kata": "Verba",
        "makna": "Tidur; beristirahat dengan mata terpejam. Sumber mencatat modom dan podom.",
        "penggunaan": "Contoh sumber: modom, = podom, tidur; podoman, tempat tidur.",
    },
    {
        "indonesian": "basah",
        "toba_batak": "maraek",
        "kelas_kata": "Adjektiva",
        "makna": "Basah; mengandung air atau terkena air. Bentuk ini tercatat pada lema aek.",
        "penggunaan": "Contoh sumber: maraek, basah (pada lema aek).",
    },
    {
        "indonesian": "kucing",
        "toba_batak": "huting",
        "kelas_kata": "Nomina",
        "makna": "Kucing; hewan mamalia peliharaan. Sumber memakai huting dalam contoh memandikan kucing dan mencatat huting mormor untuk sejenis kucing.",
        "penggunaan": "Contoh sumber: mandidi huting, memandikan kucing.",
    },
    {
        "indonesian": "tiga",
        "toba_batak": "tolu",
        "kelas_kata": "Numeralia",
        "makna": "Tiga; bilangan sesudah dua. Sumber memakai tolu dalam contoh P.B. dan nama tempat.",
        "penggunaan": "Contoh sumber: tolu do dalihan (tungku hanya tiga).",
    },
    {
        "indonesian": "delapan",
        "toba_batak": "walu",
        "kelas_kata": "Numeralia",
        "makna": "Delapan; bilangan sesudah tujuh. Sumber mencatat bentuk ualu; walu adalah variasi ejaan yang lazim.",
        "penggunaan": "Contoh sumber: ualu, delapan.",
    },
    {
        "indonesian": "sepuluh",
        "toba_batak": "sampulu",
        "kelas_kata": "Numeralia",
        "makna": "Sepuluh; bilangan sesudah sembilan. Sumber memakai sampulu dalam contoh penanggalan dan usia.",
        "penggunaan": "Contoh sumber: anggara sampulu, hari ke-10 pada penanggalan; sampulu sia taon, sembilan belas tahun.",
    },
    {
        "indonesian": "putih",
        "toba_batak": "bontar",
        "kelas_kata": "Adjektiva",
        "makna": "Putih; warna paling terang seperti kapas. Sumber memakai bontar untuk putih dalam contoh P.B.",
        "penggunaan": "Contoh sumber: P.B.: bontar hungkam, ngalingali do i (hungkam adalah putih namun dingin).",
    },
    {
        "indonesian": "hitam",
        "toba_batak": "birong",
        "kelas_kata": "Adjektiva",
        "makna": "Hitam; warna gelap seperti arang. Sumber memakai birong untuk hitam dalam contoh P.B.",
        "penggunaan": "Contoh sumber: P.B.: birong parsisiraan, tao do sian bagasan (tempat garam dari luar hitam).",
    },
    {
        "indonesian": "matahari",
        "toba_batak": "mata ni ari",
        "kelas_kata": "Nomina",
        "makna": "Matahari; bintang pusat tata surya yang menerangi bumi. Frasa ini tercatat dalam lema mata.",
        "penggunaan": "Contoh sumber: mata ni ari, matahari; arti ni mata ni ari, sinar matahari.",
    },
    {
        "indonesian": "bulan",
        "toba_batak": "bulan",
        "kelas_kata": "Nomina",
        "makna": "Bulan; satelit alami bumi; juga dipakai untuk bulan dalam penanggalan. Sumber memakai bulan pada nama bulan pariama dan frasa mata ni bulan.",
        "penggunaan": "Contoh sumber: bulan pariama, nama bulan yang ke-10; mata ni bulan, bulan.",
    },
    {
        "indonesian": "bintang",
        "toba_batak": "bintang",
        "kelas_kata": "Nomina",
        "makna": "Bintang; benda langit yang memancarkan cahaya. Sumber memakai bintang dalam frasa bintang sidongdong.",
        "penggunaan": "Contoh sumber: bintang sidongdong, bintang terang, dekat pada bulan di langit.",
    },
    {
        "indonesian": "pohon",
        "toba_batak": "hau",
        "kelas_kata": "Nomina",
        "makna": "Pohon; tumbuhan berkayu. Sumber memberi padanan hau dengan kayu dan pohon kayu.",
        "penggunaan": "Contoh sumber: hau, kayu, pohon kayu.",
    },
    {
        "indonesian": "anak",
        "toba_batak": "anak",
        "kelas_kata": "Nomina",
        "makna": "Anak; keturunan atau orang yang masih muda. Bentuk ini juga menjadi kepala entri sumber.",
        "penggunaan": "Contoh sumber: anak laki-laki, anak jantan; maranak, beranak.",
    },
    {
        "indonesian": "adik",
        "toba_batak": "anggi",
        "kelas_kata": "Nomina",
        "makna": "Adik; saudara yang lebih muda. Sumber mencatat anggi untuk adik laki-laki atau perempuan.",
        "penggunaan": "Contoh sumber: anggi, adik laki-laki atau perempuan.",
    },
    {
        "indonesian": "guru",
        "toba_batak": "guru",
        "kelas_kata": "Nomina",
        "makna": "Guru; pendidik. Bentuk pinjaman yang lazim dalam bahasa Batak Toba; sumber juga mencatat pangajari untuk pengajar atau guru.",
        "penggunaan": "Contoh sumber: pangajari, pengajar, guru (pada lema aji).",
    },
    {
        "indonesian": "buku",
        "toba_batak": "pustaha",
        "kelas_kata": "Nomina",
        "makna": "Buku tradisional Batak yang ditulis pada kulit kayu; sumber juga memakai pustaha untuk pustaka atau buku pengetahuan.",
        "penggunaan": "Contoh sumber: pustaha, pustaka, buku diperbuat dari kulit kayu dalam mana dituliskan segala pengetahuan.",
    },
    {
        "indonesian": "apa",
        "toba_batak": "aha",
        "kelas_kata": "Pronomina",
        "makna": "Apa; kata tanya untuk menanyakan benda atau hal. Sumber mencatat aha sebagai kata bertanya dan memuat contoh manang aha, apa pun.",
        "penggunaan": "Contoh sumber: manang aha, apa pun; aha bahenon, apa bisa diperbuat?",
    },
    {
        "indonesian": "siapa",
        "toba_batak": "ise",
        "kelas_kata": "Pronomina",
        "makna": "Siapa; kata tanya untuk menanyakan orang. Bentuk ise muncul dalam contoh sumber, antara lain manang ise, siapa juga, dan tahe ise, siapa itu gerangan.",
        "penggunaan": "Contoh sumber: manang ise, siapa juga; ise ma natarhona mandok soara, siapa yang sok berani bersuara.",
    },
    {
        "indonesian": "tahu",
        "toba_batak": "boto",
        "kelas_kata": "Verba",
        "makna": "Tahu; mengetahui atau mengenal. Bentuk dasar boto muncul dalam huboto (saya tahu) dan umboto (mengetahui) pada contoh sumber.",
        "penggunaan": "Contoh sumber: nunga huboto i, saya telah mengetahuinya; na so umboto adat, orang yang tidak mengetahui tatakrama adat.",
    },
    {
        "indonesian": "dia",
        "toba_batak": "ibana",
        "kelas_kata": "Pronomina",
        "makna": "Dia; pronomina orang ketiga tunggal. Sumber mencatat ibana dengan keterangan ia, dia (sebenarnya: dirinya).",
        "penggunaan": "Contoh sumber: ibana, ia, dia (sebenarnya: dirinya).",
    },
    {
        "indonesian": "jangan",
        "toba_batak": "unang",
        "kelas_kata": "Adverbia",
        "makna": "Jangan; kata larangan. Sumber mencatat unang dengan makna jangan, agar tidak, dan memuat contoh unang ho laho.",
        "penggunaan": "Contoh sumber: unang ho laho, jangan pergi.",
    },
    {
        "indonesian": "belum",
        "toba_batak": "ndang dope",
        "kelas_kata": "Adverbia",
        "makna": "Belum; belum terjadi atau belum selesai. Sumber mencatat frasa ndang dope pada lema dope dengan makna belum.",
        "penggunaan": "Contoh sumber: ndang dope, belum.",
    },
    {
        "indonesian": "dengar",
        "toba_batak": "bege",
        "kelas_kata": "Verba",
        "makna": "Dengar; menangkap bunyi dengan telinga. Sumber mencatat umbege, mendengar, pada lema bege.",
        "penggunaan": "Contoh sumber: umbege, mendengar; tarbege, kedengaran, terdengar.",
    },
    {
        "indonesian": "berkata",
        "toba_batak": "mandok",
        "kelas_kata": "Verba",
        "makna": "Berkata; mengucapkan kata atau mengatakan sesuatu. Sumber mencatat mandok pada lema dok dengan makna mengatakan, berbicara.",
        "penggunaan": "Contoh sumber: mandok, mengatakan, berbicara; mandokhon, memerintahkan, menyuruh, menyebut.",
    },
    {
        "indonesian": "baca",
        "toba_batak": "jaha",
        "kelas_kata": "Verba",
        "makna": "Baca; memahami isi tulisan. Sumber mencatat jaha dengan bentuk manjaha dan jumaha yang berarti membaca.",
        "penggunaan": "Contoh sumber: manjaha, membaca; jumahai, banyak membaca.",
    },
    {
        "indonesian": "tetangga",
        "toba_batak": "hombar bagas",
        "kelas_kata": "Nomina",
        "makna": "Tetangga; orang yang tinggal berdekatan. Sumber mencatat frasa hombar bagas, tetangga, pada lema hombar.",
        "penggunaan": "Contoh sumber: hombar bagas, tetangga.",
    },
    {
        "indonesian": "toko",
        "toba_batak": "lapo",
        "kelas_kata": "Nomina",
        "makna": "Toko atau kedai; tempat berjualan. Sumber mencatat lapo dengan makna kedai, warung, lepau.",
        "penggunaan": "Contoh sumber: lapo, kedai, warung, lepau.",
    },
    {
        "indonesian": "rumput",
        "toba_batak": "duhut",
        "kelas_kata": "Nomina",
        "makna": "Rumput; tumbuhan rendah berbatang lunak. Sumber mencatat duhut dengan makna rumput.",
        "penggunaan": "Contoh sumber: duhut, rumput; manduhuti, merumput, mencabut rumput.",
    },
    {
        "indonesian": "waktu",
        "toba_batak": "tingki",
        "kelas_kata": "Nomina",
        "makna": "Waktu; saat atau jangka tertentu. Sumber mencatat tingki dengan makna masa, jaman, jangka waktu tertentu, waktu, saat.",
        "penggunaan": "Contoh sumber: tingki, masa, jangka waktu tertentu, waktu, saat.",
    },
    {
        "indonesian": "sekarang",
        "toba_batak": "saonari",
        "kelas_kata": "Adverbia",
        "makna": "Sekarang; waktu ini. Sumber mencatat saonari dengan makna sekarang; bentuk nuaeng juga tercatat untuk sekarang.",
        "penggunaan": "Contoh sumber: saonari, sekarang.",
    },
    {
        "indonesian": "minggu",
        "toba_batak": "minggu",
        "kelas_kata": "Nomina",
        "makna": "Minggu; hari Minggu atau hari ibadah. Sumber mencatat minggu pada frasa ari minggu dan kata turunan marminggu.",
        "penggunaan": "Contoh sumber: ari minggu, hari minggu; marminggu, merayakan hari minggu, pergi ke gereja.",
    },
    {
        "indonesian": "belajar",
        "toba_batak": "marsiajar",
        "kelas_kata": "Verba",
        "makna": "Belajar; berusaha memperoleh pengetahuan. Sumber mencatat marsiajar, belajar, pada lema ajar.",
        "penggunaan": "Contoh sumber: marsiajar, belajar; parsiajaran, pelajaran.",
    },
    {
        "indonesian": "mengajar",
        "toba_batak": "mangajari",
        "kelas_kata": "Verba",
        "makna": "Mengajar; memberikan pelajaran atau pengetahuan. Sumber mencatat mangajari, mengajar, pada lema ajar.",
        "penggunaan": "Contoh sumber: mangajari, mengajar; mangajarhon, mengajarkan.",
    },
    {
        "indonesian": "petang",
        "toba_batak": "potang",
        "kelas_kata": "Nomina",
        "makna": "Petang; waktu menjelang malam. Sumber mencatat potang dengan makna petang dan frasa potang ari, malam.",
        "penggunaan": "Contoh sumber: potang, petang; potang ari, malam.",
    },
    {
        "indonesian": "sore",
        "toba_batak": "potang",
        "kelas_kata": "Nomina",
        "makna": "Sore; waktu menjelang malam. Sumber mencatat potang dengan makna petang dan frasa potang ari, malam.",
        "penggunaan": "Contoh sumber: potang, petang; potang ari, malam.",
    },
    {
        "indonesian": "malam",
        "toba_batak": "borngin",
        "kelas_kata": "Nomina",
        "makna": "Malam; waktu setelah petang. Bentuk borngin muncul dalam contoh dan peribahasa sumber, misalnya indahan ni mate borngin, malam itu adalah makanan mata.",
        "penggunaan": "Contoh sumber: indahan ni mate borngin, malam itu adalah makanan mata.",
    },
    {
        "indonesian": "pagi",
        "toba_batak": "sogot",
        "kelas_kata": "Nomina",
        "makna": "Pagi; waktu awal hari. Sumber mencatat sogot dengan makna pagi-pagi benar, pada pagi hari.",
        "penggunaan": "Contoh sumber: sogot, pagi-pagi benar, pada pagi hari; sumogot, pagi-pagi benar.",
    },
    {
        "indonesian": "siang",
        "toba_batak": "arian",
        "kelas_kata": "Nomina",
        "makna": "Siang; waktu ketika matahari tinggi. Sumber mencatat arian, pada siang hari, pada lema ari.",
        "penggunaan": "Contoh sumber: arian, pada siang hari; narian, tadi siang.",
    },
]

# Kunci yang dilindungi oleh kontrak pengujian / kualitas data.
SKIP_KEYS = {"mamorso"}
PROTECTED_KEYS = {"paman": {"tulang"}}
SKIP_DERIVED_HEADS = {"aek"}


# ---------------------------------------------------------------------------
# Utilitas
# ---------------------------------------------------------------------------

def split_inline(line: str) -> list[str]:
    return INLINE_PAT.split(line)


def split_top(text: str, separator: str = ";") -> list[str]:
    out: list[str] = []
    buf: list[str] = []
    depth = 0
    for ch in text:
        if ch == "(":
            depth += 1
        elif ch == ")" and depth:
            depth -= 1
        if ch == separator and depth == 0:
            out.append("".join(buf))
            buf = []
        else:
            buf.append(ch)
    out.append("".join(buf))
    return out


def strip_marker(segment: str) -> str:
    segment = segment.strip()
    segment = re.sub(r"^(?:I|II|III|IV|V|VI|VII)(?:\.|,|\s)\s*", "", segment)
    segment = re.sub(r"^\d+\.\s*", "", segment)
    segment = re.sub(r"^=\s*", "", segment)
    return segment.strip()


def compact(text: str) -> str:
    return re.sub(r"\s+", " ", text).strip()


# ---------------------------------------------------------------------------
# Parser Sumber
# ---------------------------------------------------------------------------

def parse_first_entry(text: str) -> dict | None:
    text = text.strip()
    if not text or text[0].islower() or text.startswith("*") or text.startswith("Huruf"):
        return None
    crossref = False
    eq_match = re.match(r"^([A-Za-z][A-Za-z'\-]*(?:\s+(?:I|II|III|IV|V|VI)\.?)?)\s*=\s*(.*)$", text)
    comma_index = text.find(",")
    if eq_match and (comma_index == -1 or text.find("=") < comma_index):
        head_raw, defn = eq_match.group(1), eq_match.group(2)
        crossref = True
    else:
        if comma_index == -1:
            return None
        head_raw, defn = text.split(",", 1)
    head_raw = head_raw.strip()
    defn = defn.strip()

    roman = re.match(r"^([A-Za-z][A-Za-z'\-]*)\s+(I|II|III|IV|V|VI)\.?\s*(.*)$", head_raw)
    if roman:
        rest = roman.group(3).strip()
        if not rest or not rest[0].isupper() or rest.startswith(("bdk", "lih")):
            head_raw = roman.group(1)
            defn = ((rest + ", ") if rest else "") + defn
    head_raw = re.sub(r"\s+(?:I|II|III|IV|V|VI)\.?$", "", head_raw).strip()

    head_wo_notes = compact(re.sub(r"\([^)]*\)", " ", head_raw))
    words = head_wo_notes.split()
    if not words:
        return None
    if len(words) > 1:
        first, tail = words[0], words[1:]
        move_tail = False
        for word in tail:
            low = word.lower()
            if low in STOP_SINGLE or low.endswith("nya"):
                move_tail = True
            if low.startswith(("meng", "meny", "mem", "men", "ber", "ter")):
                move_tail = True
            if low.startswith(BATAK_PREFIXES) and first.lower() in low:
                move_tail = True
        if move_tail:
            head_raw = first
            defn = " ".join(tail) + ", " + defn
        else:
            if len(words) > 3 or any(w.lower() in STOP_SINGLE or w.lower().endswith("nya") for w in words):
                return None
            head_raw = head_wo_notes
    else:
        head_raw = words[0]

    head = compact(re.sub(r"\([^)]*\)", " ", head_raw)).strip(" .,;:-'\"`").lower()
    if not re.fullmatch(r"[a-z][a-z'\-]*(?: [a-z][a-z'\-]*){0,2}", head):
        return None
    defn = compact(defn)
    if not defn:
        return None
    return {"head": head, "defn": defn, "crossref": crossref, "raw": text}


def parse_source(raw: str) -> tuple[list[dict], list[str]]:
    blocks = [block.strip("\n") for block in re.split(r"\n\s*\n", raw) if block.strip()]
    entries: list[dict] = []
    rejected: list[str] = []
    for block in blocks:
        current: dict | None = None

        def flush() -> None:
            nonlocal current
            if current is not None:
                entries.append(current)
                current = None

        for rawline in block.split("\n"):
            line = rawline.strip()
            if not line:
                continue
            for chunk_index, chunk in enumerate(split_inline(line)):
                chunk = chunk.strip()
                if not chunk:
                    continue
                if current is None:
                    current = {"text": chunk}
                elif chunk_index > 0 or LINE_START_PAT.match(chunk):
                    flush()
                    current = {"text": chunk}
                else:
                    prev = current["text"]
                    if prev.endswith("-") and chunk[:1].islower():
                        current["text"] = prev[:-1] + chunk
                    else:
                        current["text"] = prev + " " + chunk
        flush()

    parsed: list[dict] = []
    for item in entries:
        entry = parse_first_entry(item["text"])
        if entry:
            parsed.append(entry)
        else:
            rejected.append(item["text"][:130])
    for index, entry in enumerate(parsed):
        entry["id"] = index
    return parsed, rejected


# ---------------------------------------------------------------------------
# Ekstraksi Kunci
# ---------------------------------------------------------------------------

def is_batak_derived(candidate: str, head: str) -> bool:
    cand = candidate.lower().strip()
    low_head = head.lower().strip()
    if cand in ALLOW_DERIVED or cand in COMMON_INDO or cand == low_head:
        return False
    if not cand:
        return False
    flat = cand.replace(" ", "")
    if len(low_head) >= 4 and low_head in flat:
        return True
    if len(low_head) == 3:
        if flat == low_head * 2:
            return True
        if low_head in flat and cand.startswith(
            ("mang", "mam", "man", "mar", "ma", "mo", "me", "mu", "pa", "par", "pang", "si", "na", "ha", "sa", "tar", "di", "hu", "ha", "su")
        ):
            return True
    tokens = cand.split()
    if len(tokens) > 1 and low_head in tokens and low_head not in COMMON_INDO:
        return True
    # Prefiks khas Batak yang tidak lazim pada kata serapan Indonesia.
    if cand.startswith(("mang", "mam", "man", "mar")):
        return True
    if cand.startswith("par") and cand.endswith(("an", "on", "na")):
        return True
    for prefix in ("masi", "mardi", "pari", "sari", "pang", "par", "tar", "si", "na", "ha", "sa", "ma", "pa", "di", "hu", "su", "mu", "me", "mo"):
        if not cand.startswith(prefix):
            continue
        stem = cand[len(prefix) :]
        stem = re.sub(r"(?:hon|kon|on|an|na|i)$", "", stem)
        if len(stem) >= 3 and len(low_head) >= 3:
            if stem == low_head or stem.startswith(low_head) or low_head.startswith(stem):
                return True
            if stem[:4] == low_head[:4] and abs(len(stem) - len(low_head)) <= 2:
                return True
            if (
                len(stem) >= 4
                and len(low_head) >= 4
                and SequenceMatcher(None, stem, low_head).ratio() >= 0.8
            ):
                return True
        break
    if len(low_head) >= 5 and len(cand) >= 5 and " " not in cand:
        if SequenceMatcher(None, cand, low_head).ratio() >= 0.8:
            return True
    return False


def normalize_key(candidate: str) -> str:
    raw = compact(candidate.lower()).strip(" .,;:-'\"")
    raw = re.sub(r"([a-z])-\s+([a-z])", r"\1-\2", raw)
    raw = re.sub(r"\s+-\s*", "-", raw)
    raw = HYPHEN_PREFIX.sub(lambda match: match.group(1) + match.group(2), raw)
    raw = compact(raw).strip(".,;:-'\"")
    return KEY_FIXES.get(raw, raw)


def valid_key(candidate: str, head: str, heads: set[str], allow_equals_head: bool = False) -> str | None:
    raw = normalize_key(candidate)
    if not raw or len(raw) < 2 or len(raw) > 32:
        return None
    if not re.fullmatch(r"[a-z][a-z'\- ]*", raw):
        return None
    words = raw.split()
    if len(words) > 3:
        return None
    if raw in BAD_DERIVED_KEYS:
        return None
    if any(word in BATAK_CONTENT for word in words):
        return None
    if any(word.startswith("-") or word.endswith("-") or "--" in word for word in words):
        return None
    if len(words) == 1:
        if raw in KEY_STOP_SINGLE or raw in BATAK_MARKERS or len(raw) < 3:
            return None
        if re.fullmatch(r"([a-z]{2,8})\1", raw) and raw not in COMMON_INDO:
            return None
        if raw in heads and raw not in COMMON_INDO and not (allow_equals_head and raw == head):
            return None
    else:
        if any(word in MULTI_BAN or word in BATAK_MARKERS for word in words):
            return None
        if any(word.endswith("nya") for word in words):
            return None
        if head in words and head not in COMMON_INDO:
            return None
    if raw.startswith(MARKER_PREFIXES):
        return None
    if any(marker in raw for marker in CROSSREF_MARKERS):
        return None
    if is_batak_derived(raw, head):
        return None
    if raw == head and not allow_equals_head and raw not in COMMON_INDO:
        return None
    return raw


VARIANT_LABELS = {
    "bentuk varian", "varian", "juga", "lih", "lihat", "bdk", "bandingkan", "sej", "sejenis",
}


def clean_piece(piece: str) -> str:
    text = compact(re.sub(r"\([^)]*\)", " ", piece))
    text = text.strip(" .,;:-'\"“”`")
    if ":" in text:
        left, right = text.split(":", 1)
        if compact(left).lower() in VARIANT_LABELS:
            return ""
        if not right.strip():
            return ""
        text = right.strip()
    return text


def looks_like_batak_piece(text: str, head: str, heads: set[str]) -> bool:
    low = text.lower().strip()
    if not low:
        return False
    tokens = re.findall(r"[a-z][a-z'\-]*", low)
    if not tokens:
        return False
    if any(token in BATAK_MARKERS for token in tokens):
        return True
    if is_batak_derived(low, head):
        return True
    if len(tokens) > 1 and head in tokens and head not in COMMON_INDO:
        return True
    if len(tokens) == 1 and low in heads and low != head and low not in COMMON_INDO:
        return True
    return False


def fallback_key(segments: list[str], head: str, heads: set[str], crossref_target: str | None) -> str | None:
    for segment in segments[:2]:
        text = compact(re.sub(r"\([^)]*\)", " ", segment))
        text = strip_marker(text)
        if not text:
            continue
        text = re.sub(
            r"^(?:kata|sebutan|istilah|panggilan)\s+(?:[a-z]+\s+){0,3}untuk\s+",
            "",
            text,
            flags=re.I,
        )
        if crossref_target:
            text = re.sub(r"^" + re.escape(crossref_target) + r"\b[,\s]*", "", text, flags=re.I)
        text = re.sub(r"^(?:bdk|lih|msl)\s+[A-Za-z'\-]+\s*,?\s*", "", text, flags=re.I)
        text = re.sub(r"^(?:sej|sejenis)\s+", "", text, flags=re.I)
        text = re.sub(r"^=\s*[A-Za-z'\-]+\s*,?\s*", "", text)
        text = text.strip(" .,;:-'\"")
        if ":" in text:
            left, right = text.split(":", 1)
            if left.lower().strip() in {"seruan", "kata", "sebutan", "panggilan"}:
                return None
            if right.strip():
                text = right.strip()
        if any(ch in text for ch in "!?="):
            return None
        tokens = re.findall(r"[A-Za-z][A-Za-z'\-]*", text)
        if not tokens:
            continue
        # Lewati token Batak/penanda di awal, tetapi jangan melompati kata
        # fungsi Indonesia karena dapat membalik makna (mis. "tidak tahu adat").
        for token in tokens[:8]:
            low = token.lower()
            if len(low) < 2 or low in {"i", "ii", "iii", "iv", "v", "vi", "vii"}:
                continue
            if low in BATAK_MARKERS or is_batak_derived(low, head):
                continue
            if len(low) < 3 or low in KEY_STOP_SINGLE or low in FALLBACK_SKIP:
                return None
            return valid_key(low, head, heads)
        return None
    return None


def alias_target(entry: dict, heads: set[str]) -> str | None:
    text = strip_marker(entry["defn"])
    match = re.match(r"^(?:=\s*|\(=\s*|lih\.?\s+|lihat\s+)([A-Za-z][A-Za-z'\-]+)", text, re.I)
    if match:
        target = match.group(1).lower()
        if target != entry["head"]:
            return target
    pure = re.fullmatch(r"([a-z][a-z'\-]+)\.?", text.strip().lower())
    if pure and pure.group(1) != entry["head"] and pure.group(1) in heads:
        return pure.group(1)
    return None


def extract_source_keys(parsed: list[dict]) -> tuple[list[dict], Counter]:
    heads = {entry["head"] for entry in parsed}
    by_head: dict[str, list[dict]] = defaultdict(list)
    for entry in parsed:
        by_head[entry["head"]].append(entry)

    for entry in parsed:
        head = entry["head"]
        defn = entry["defn"]
        crossref_target = None
        if entry["crossref"]:
            match = re.match(r"^([a-zA-Z'\-]+)", defn)
            if match:
                crossref_target = match.group(1).lower()
        segments = [strip_marker(part) for part in split_top(defn, ";")]
        keys: list[str] = []
        first_clause = segments[0] if segments else ""
        malformed_note = bool(re.match(r"^bdk\s", defn, re.I))
        batak_lead = False
        saw_content = False
        if first_clause and not malformed_note:
            for piece_index, piece in enumerate(split_top(first_clause, ",")):
                if len(keys) >= 6:
                    break
                cleaned = clean_piece(piece)
                if not cleaned:
                    continue
                if not saw_content:
                    saw_content = True
                    batak_lead = looks_like_batak_piece(cleaned, head, heads)
                low = cleaned.lower()
                if low.startswith(MARKER_PREFIXES) or any(marker in low for marker in CROSSREF_MARKERS):
                    continue
                if "=" in cleaned or "!" in cleaned or "?" in cleaned:
                    continue
                if crossref_target:
                    cleaned = re.sub(
                        r"^" + re.escape(crossref_target) + r"\b[,\s]*",
                        "",
                        cleaned,
                        flags=re.I,
                    ).strip()
                allow_equals_head = piece_index == 0 and len(cleaned.split()) == 1
                key = valid_key(cleaned, head, heads, allow_equals_head=allow_equals_head)
                if key and key not in keys:
                    keys.append(key)
        entry["segments"] = segments
        entry["target"] = crossref_target
        entry["keys"] = keys
        entry["malformed_note"] = malformed_note
        entry["batak_lead"] = batak_lead

    # Bentuk varian murni (= target / lih target) mewarisi kunci target.
    resolved = 0
    for _ in range(3):
        changed = False
        for entry in parsed:
            if entry["keys"]:
                continue
            target = alias_target(entry, heads) or entry.get("target")
            if not target or target == entry["head"]:
                continue
            target_entries = by_head.get(target, [])
            inherited: list[str] = []
            for target_entry in target_entries:
                for key in target_entry["keys"]:
                    if key not in inherited:
                        inherited.append(key)
            if inherited:
                entry["keys"] = inherited[:6]
                entry["alias_of"] = target
                resolved += 1
                changed = True
        if not changed:
            break

    # Fallback: ambil kata isi pertama dari klausa utama.
    fallback_count = 0
    for entry in parsed:
        if entry["keys"] or entry.get("malformed_note") or entry.get("batak_lead"):
            continue
        crossref_target = entry.get("target")
        if entry["crossref"]:
            match = re.match(r"^([a-zA-Z'\-]+)", entry["defn"])
            if match:
                crossref_target = match.group(1).lower()
        key = fallback_key(entry["segments"], entry["head"], heads, crossref_target)
        if key:
            entry["keys"] = [key]
            fallback_count += 1

    key_counts: Counter = Counter()
    for entry in parsed:
        for key in entry["keys"]:
            key_counts[key] += 1
    return parsed, key_counts


# ---------------------------------------------------------------------------
# Pembersih Teks Turunan
# ---------------------------------------------------------------------------

def source_meaning(defn: str, limit: int = 420) -> str:
    text = compact(defn)
    text = re.sub(r"^=\s*", "Bentuk varian: ", text)
    if len(text) <= limit:
        return text
    cut = -1
    for index in range(limit - 1, 180, -1):
        if text[index] in ";.":
            cut = index
            break
    if cut < 0:
        for index in range(limit - 1, 180, -1):
            if text[index] == " ":
                cut = index
                break
    if cut < 0:
        cut = limit
    excerpt = text[:cut].rstrip(" ,;")
    return excerpt + " ..."


def source_usage(defn: str, limit: int = 300) -> str:
    for segment in split_top(defn, ";"):
        match = re.search(r"\bP\.B\.?\s*:?\s*", segment)
        if not match:
            continue
        text = compact(segment[match.end() :]).strip(" .")
        if not text:
            continue
        if len(text) > limit:
            cut = text.rfind(" ", 0, limit)
            if cut < 120:
                cut = limit
            text = text[:cut].rstrip(" ,;") + " ..."
        return "P.B.: " + text
    return ""


# ---------------------------------------------------------------------------
# Main
# ---------------------------------------------------------------------------

def load_curated(path: Path) -> list[dict]:
    with path.open(encoding="utf-8-sig", newline="") as handle:
        rows = list(csv.DictReader(handle))
    for index, row in enumerate(rows):
        if list(row.keys()) != COLUMNS:
            raise SystemExit(f"Header baseline tidak sesuai pada {path}: {list(row.keys())}")
        for column in ("no", "indonesian", "toba_batak", "kelas_kata"):
            if not (row.get(column) or "").strip():
                raise SystemExit(f"Kolom wajib kosong pada baris {index + 2}: {column}")
    return rows


def build(curated_path: Path, source_path: Path, output_path: Path) -> dict:
    curated = load_curated(curated_path)
    raw = source_path.read_text(encoding="utf-8")
    parsed, rejected = parse_source(raw)
    parsed, key_counts = extract_source_keys(parsed)

    rows: list[dict] = []
    seen_pairs: set[tuple[str, str]] = set()
    stats = Counter()

    def add_row(indonesian: str, toba_batak: str, kelas_kata: str, makna: str, penggunaan: str, origin: str) -> bool:
        indo = compact(indonesian).lower()
        batak = compact(toba_batak).lower()
        if not indo or not batak or not compact(kelas_kata):
            return False
        if indo in SKIP_KEYS:
            return False
        if indo in PROTECTED_KEYS and batak not in PROTECTED_KEYS[indo]:
            return False
        pair = (indo, batak)
        if pair in seen_pairs and origin != "curated":
            return False
        seen_pairs.add(pair)
        row = {
            "no": "",
            "indonesian": indo,
            "toba_batak": batak,
            "kelas_kata": compact(kelas_kata),
            "makna": compact(makna),
            "penggunaan": compact(penggunaan),
        }
        rows.append(row)
        stats[origin] += 1
        return True

    for row in curated:
        add_row(
            row["indonesian"],
            row["toba_batak"],
            row["kelas_kata"],
            row["makna"],
            row["penggunaan"],
            "curated",
        )

    for gap in GAP_FILLS:
        add_row(
            gap["indonesian"],
            gap["toba_batak"],
            gap["kelas_kata"],
            gap["makna"],
            gap["penggunaan"],
            "gap_fill",
        )

    for entry in parsed:
        if not entry["keys"] or entry["head"] in SKIP_DERIVED_HEADS:
            continue
        makna = source_meaning(entry["defn"])
        penggunaan = source_usage(entry["defn"])
        for key in entry["keys"]:
            add_row(key, entry["head"], "Lema", makna, penggunaan, "derived")

    for index, row in enumerate(rows):
        row["no"] = str(index)

    widths = Counter(len(row) for row in rows)
    if set(widths) != {len(COLUMNS)}:
        raise SystemExit(f"Jumlah kolom tidak konsisten: {widths}")
    if any(not row["indonesian"] or not row["toba_batak"] or not row["kelas_kata"] for row in rows):
        raise SystemExit("Ada baris dengan kolom wajib kosong setelah penggabungan")
    if any(row["indonesian"] == "mamorso" for row in rows):
        raise SystemExit("Kunci mamorso tidak boleh muncul di arah Indonesia ke Batak")
    if any(row["indonesian"] == "paman" and row["toba_batak"] != "tulang" for row in rows):
        raise SystemExit("Kunci paman hanya boleh berpadanan dengan tulang")

    with output_path.open("w", encoding="utf-8-sig", newline="") as handle:
        writer = csv.DictWriter(handle, fieldnames=COLUMNS, lineterminator="\n")
        writer.writeheader()
        writer.writerows(rows)

    indo_keys = {row["indonesian"] for row in rows}
    batak_keys = {row["toba_batak"] for row in rows}
    source_with_keys = sum(1 for entry in parsed if entry["keys"])
    return {
        "rows": len(rows),
        "origin": dict(stats),
        "source_entries": len(parsed),
        "source_with_keys": source_with_keys,
        "source_alias_resolved": sum(1 for entry in parsed if entry.get("alias_of")),
        "source_rejected": len(rejected),
        "unique_indonesian": len(indo_keys),
        "unique_batak": len(batak_keys),
        "top_keys": key_counts.most_common(15),
        "rejected": rejected,
    }


def main() -> None:
    parser = argparse.ArgumentParser(description="Bangun dataset kamus Bahasa Batak Toba.")
    parser.add_argument("--curated", type=Path, default=DEFAULT_CURATED)
    parser.add_argument("--source", type=Path, default=DEFAULT_SOURCE)
    parser.add_argument("--output", type=Path, default=DEFAULT_OUTPUT)
    args = parser.parse_args()
    report = build(args.curated, args.source, args.output)
    print(f"Dataset ditulis ke {args.output}")
    for key, value in report.items():
        if key in {"top_keys", "rejected"}:
            continue
        print(f"  {key}: {value}")
    print("  top_keys:")
    for key, count in report["top_keys"]:
        print(f"    {key}: {count}")
    print("  rejected_source_blocks:")
    for item in report["rejected"]:
        print(f"    - {item}")


if __name__ == "__main__":
    main()
