// Port logika kamus untuk fungsi serverless Vercel.
// Kontrak pencarian, saran, dan acak mengikuti backend C++ (referensi utama).
"use strict";

const fs = require("node:fs");
const path = require("node:path");

const CSV_NAME = "toba_batak_dengan_keterangan-v2.csv";
const EXPECTED_HEADER = [
  "no",
  "indonesian",
  "toba_batak",
  "kelas_kata",
  "makna",
  "penggunaan",
];

const GIMMICK_RULES = [
  {
    triggers: ["tulang"],
    video: "/assets/easter_eggs/gif/tulang.mp4",
    audio: "/assets/easter_eggs/audio/tulang.wav",
    caption: "Tulang: panggilan untuk paman dalam keluarga Batak Toba.",
  },
  {
    triggers: ["palsu", "mamorso"],
    video: "/assets/easter_eggs/gif/mardua_holong.mp4",
    audio: "/assets/easter_eggs/audio/mardua_holong.wav",
    caption: "Mardua Holong (reff), media untuk kata palsu dan mamorso.",
  },
  {
    triggers: ["hidup", "mangolu"],
    video: "/assets/easter_eggs/gif/hidup_jokowi.mp4",
    audio: "/assets/easter_eggs/audio/hidup_jokowi.wav",
    caption: "Hidup: mangolu, media untuk kata hidup dan mangolu.",
  },
];

let cached = null;

function isAsciiSpace(char) {
  return (
    char === " " ||
    char === "\t" ||
    char === "\n" ||
    char === "\v" ||
    char === "\f" ||
    char === "\r"
  );
}

function trimAscii(value) {
  let start = 0;
  let end = value.length;
  while (start < end && isAsciiSpace(value[start])) start += 1;
  while (end > start && isAsciiSpace(value[end - 1])) end -= 1;
  return value.slice(start, end);
}

function normalize(value) {
  const trimmed = trimAscii(String(value));
  let result = "";
  for (let index = 0; index < trimmed.length; index += 1) {
    const code = trimmed.charCodeAt(index);
    result +=
      code >= 65 && code <= 90
        ? String.fromCharCode(code + 32)
        : trimmed[index];
  }
  return result;
}

function parseRecord(record, fields) {
  fields.length = 0;
  let field = "";
  let quoted = false;
  let afterQuote = false;

  for (let index = 0; index < record.length; index += 1) {
    const char = record[index];
    if (quoted) {
      if (char === '"') {
        if (index + 1 < record.length && record[index + 1] === '"') {
          field += '"';
          index += 1;
        } else {
          quoted = false;
          afterQuote = true;
        }
      } else {
        field += char;
      }
    } else if (char === ",") {
      fields.push(trimAscii(field));
      field = "";
      afterQuote = false;
    } else if (char === '"') {
      if (trimAscii(field) !== "" || afterQuote) return "invalid";
      field = "";
      quoted = true;
    } else {
      if (afterQuote && !isAsciiSpace(char)) return "invalid";
      if (!afterQuote) field += char;
    }
  }

  if (quoted) return "incomplete";
  fields.push(trimAscii(field));
  return "valid";
}

function parseInteger(value) {
  if (!/^[0-9]+$/.test(value)) return null;
  const parsed = Number(value);
  if (!Number.isSafeInteger(parsed) || parsed > 2147483647) return null;
  return parsed;
}

function parseCsv(text) {
  let source = text;
  if (source.charCodeAt(0) === 0xfeff) source = source.slice(1);
  const lines = source.split("\n").map((line) =>
    line.endsWith("\r") ? line.slice(0, -1) : line,
  );
  if (lines.length === 0) throw new Error("File CSV kosong");

  const headerFields = [];
  if (parseRecord(lines[0], headerFields) !== "valid") {
    throw new Error("Header CSV tidak valid");
  }
  if (
    headerFields.length !== EXPECTED_HEADER.length ||
    headerFields.some((name, index) => name !== EXPECTED_HEADER[index])
  ) {
    throw new Error(
      "Header CSV tidak sesuai; wajib: no,indonesian,toba_batak,kelas_kata,makna,penggunaan",
    );
  }

  const entries = [];
  let record = "";
  const fields = [];

  for (let lineIndex = 1; lineIndex < lines.length; lineIndex += 1) {
    record = record === "" ? lines[lineIndex] : `${record}\n${lines[lineIndex]}`;
    let status = parseRecord(record, fields);
    while (status === "incomplete") {
      lineIndex += 1;
      if (lineIndex >= lines.length) {
        throw new Error("CSV memiliki kutip tidak valid");
      }
      record += `\n${lines[lineIndex]}`;
      status = parseRecord(record, fields);
    }
    if (status === "invalid") throw new Error("Format kutip CSV tidak valid");
    if (trimAscii(record) === "") {
      record = "";
      continue;
    }
    if (fields.length !== 6) {
      throw new Error("Jumlah kolom CSV salah");
    }
    const no = parseInteger(fields[0]);
    if (no === null) {
      throw new Error("Kolom no tidak valid");
    }
    if (!fields[1] || !fields[2] || !fields[3]) {
      throw new Error("Nilai wajib CSV kosong");
    }
    entries.push({
      no,
      indonesian: fields[1],
      toba_batak: fields[2],
      kelas_kata: fields[3],
      makna: fields[4],
      penggunaan: fields[5],
    });
    record = "";
  }

  if (entries.length === 0) throw new Error("Dataset CSV tidak memiliki baris data");
  return entries;
}

function resolveCsvPath() {
  const candidates = [
    process.env.KAMUS_CSV,
    path.join(process.cwd(), "data", CSV_NAME),
    path.join(__dirname, "..", "data", CSV_NAME),
  ].filter(Boolean);
  for (const candidate of candidates) {
    if (fs.existsSync(candidate)) return candidate;
  }
  throw new Error(`Dataset CSV tidak ditemukan: ${CSV_NAME}`);
}

function compareKeys(left, right) {
  return Buffer.compare(left.bytes, right.bytes);
}

function buildIndex(entries, field) {
  const map = new Map();
  entries.forEach((entry, index) => {
    const key = normalize(entry[field]);
    let node = map.get(key);
    if (!node) {
      node = {
        key,
        partOfSpeech: entry.kelas_kata,
        payloads: [],
      };
      map.set(key, node);
    }
    node.payloads.push(index);
  });
  const sortedKeys = Array.from(map.keys(), (key) => ({
    key,
    bytes: Buffer.from(key, "utf8"),
  }));
  sortedKeys.sort(compareKeys);
  return { map, sortedKeys };
}

function loadDictionary() {
  if (cached) return cached;
  const csvPath = resolveCsvPath();
  const entries = parseCsv(fs.readFileSync(csvPath, "utf8"));
  cached = {
    entries,
    directions: {
      "bt-id": buildIndex(entries, "toba_batak"),
      "id-bt": buildIndex(entries, "indonesian"),
    },
  };
  return cached;
}

function appendUnique(values, value) {
  if (!value) return;
  if (!values.includes(value)) values.push(value);
}

function findEntry(direction, query) {
  const dictionary = loadDictionary();
  const cleaned = normalize(query);
  if (!cleaned) return null;
  const idToBatak = direction === "id-bt";
  const index = dictionary.directions[direction];
  const node = index.map.get(cleaned);
  if (!node || node.payloads.length === 0) return null;

  const entry = dictionary.entries[node.payloads[0]];
  const translations = [];
  const batakAlternatives = [];
  const matches = [];

  for (const payloadIndex of node.payloads) {
    const row = dictionary.entries[payloadIndex];
    matches.push(row);
    appendUnique(translations, idToBatak ? row.toba_batak : row.indonesian);
    if (idToBatak) appendUnique(batakAlternatives, row.toba_batak);
  }
  if (translations.length === 0) return null;

  return {
    entry,
    key: idToBatak ? entry.indonesian : entry.toba_batak,
    translation: translations.join("; "),
    partOfSpeech: node.partOfSpeech,
    batakAlternatives,
    matches,
  };
}

function attachGimmick(result, key, translation) {
  const values = [];
  appendUnique(values, normalize(key));
  for (const part of translation.split(";")) {
    appendUnique(values, normalize(part));
  }
  for (const rule of GIMMICK_RULES) {
    if (rule.triggers.some((trigger) => values.includes(trigger))) {
      result.gimmick = {
        video: rule.video,
        audio: rule.audio,
        keterangan: rule.caption,
      };
      return;
    }
  }
}

function entryJson(view, direction) {
  const matches = [];
  const meanings = [];
  const usage = [];
  const partsOfSpeech = [];
  const rowNumbers = [];

  for (const match of view.matches) {
    matches.push({
      no: match.no,
      indonesian: match.indonesian,
      toba_batak: match.toba_batak,
      kelas_kata: match.kelas_kata,
      makna: match.makna,
      penggunaan: match.penggunaan,
    });
    appendUnique(meanings, match.makna);
    appendUnique(usage, match.penggunaan);
    appendUnique(partsOfSpeech, match.kelas_kata);
    rowNumbers.push(match.no);
  }

  const result = {
    key: view.key,
    translation: view.translation,
    dir: direction,
    kelas: view.partOfSpeech,
    kelas_kata: view.entry.kelas_kata,
    kelasKataList: partsOfSpeech,
    makna: view.entry.makna,
    maknaList: meanings,
    penggunaan: view.entry.penggunaan,
    penggunaanList: usage,
    matches,
    contoh: "",
    artiAlternatif: view.batakAlternatives,
    no: view.entry.no,
    nomorBaris: rowNumbers,
  };
  attachGimmick(result, view.key, view.translation);
  return result;
}

function lowerBound(sortedKeys, prefixBytes) {
  let low = 0;
  let high = sortedKeys.length;
  while (low < high) {
    const middle = (low + high) >> 1;
    if (Buffer.compare(sortedKeys[middle].bytes, prefixBytes) < 0) {
      low = middle + 1;
    } else {
      high = middle;
    }
  }
  return low;
}

function suggest(direction, prefix, limit) {
  if (limit === 0) return [];
  const dictionary = loadDictionary();
  const index = dictionary.directions[direction];
  const normalizedPrefix = normalize(prefix || "");
  const prefixBytes = Buffer.from(normalizedPrefix, "utf8");
  const result = [];
  let position = lowerBound(index.sortedKeys, prefixBytes);
  while (position < index.sortedKeys.length && result.length < limit) {
    const item = index.sortedKeys[position];
    if (
      item.bytes.length < prefixBytes.length ||
      !item.bytes.subarray(0, prefixBytes.length).equals(prefixBytes)
    ) {
      break;
    }
    result.push(item.key);
    position += 1;
  }
  return result;
}

function suggestFallback(direction, query, limit) {
  const candidates = [];
  if (limit === 0) return candidates;
  const dictionary = loadDictionary();
  const tree = dictionary.directions[direction].map;
  const cleaned = normalize(query);
  if (!cleaned) return candidates;

  const exists = (word) => {
    if (!word || word === cleaned) return false;
    return tree.has(word);
  };
  const collect = (word) => {
    if (!exists(word)) return;
    if (!candidates.includes(word)) candidates.push(word);
  };

  const alphabet = "abcdefghijklmnopqrstuvwxyz";
  for (let index = 0; index <= cleaned.length; index += 1) {
    for (const letter of alphabet) {
      collect(
        `${cleaned.slice(0, index)}${letter}${cleaned.slice(index)}`,
      );
    }
  }
  for (let index = 0; index < cleaned.length; index += 1) {
    for (const letter of alphabet) {
      if (letter === cleaned[index]) continue;
      collect(
        `${cleaned.slice(0, index)}${letter}${cleaned.slice(index + 1)}`,
      );
    }
  }
  for (let index = 0; index + 1 < cleaned.length; index += 1) {
    if (cleaned[index] === cleaned[index + 1]) continue;
    collect(
      `${cleaned.slice(0, index)}${cleaned[index + 1]}${cleaned[index]}${cleaned.slice(index + 2)}`,
    );
  }
  for (let index = 0; index < cleaned.length; index += 1) {
    collect(`${cleaned.slice(0, index)}${cleaned.slice(index + 1)}`);
  }

  if (candidates.length === 0 && cleaned.length >= 3) {
    for (let length = cleaned.length - 1; length >= 2; length -= 1) {
      const words = suggest(direction, cleaned.slice(0, length), limit);
      for (const word of words) collect(word);
      if (candidates.length > 0) break;
    }
  }

  const commonPrefixLength = (left, right) => {
    let length = 0;
    while (
      length < left.length &&
      length < right.length &&
      left[length] === right[length]
    ) {
      length += 1;
    }
    return length;
  };

  candidates.sort((left, right) => {
    const leftPrefix = commonPrefixLength(left, cleaned);
    const rightPrefix = commonPrefixLength(right, cleaned);
    if (leftPrefix !== rightPrefix) return rightPrefix - leftPrefix;
    const leftDelta = Math.abs(left.length - cleaned.length);
    const rightDelta = Math.abs(right.length - cleaned.length);
    if (leftDelta !== rightDelta) return leftDelta - rightDelta;
    return Buffer.compare(Buffer.from(left, "utf8"), Buffer.from(right, "utf8"));
  });

  return candidates.slice(0, limit);
}

function pickRandomEntry(direction, random = Math.random) {
  const dictionary = loadDictionary();
  const count = dictionary.entries.length;
  if (count === 0) return null;
  for (let attempt = 0; attempt < 5; attempt += 1) {
    const rawIndex = Math.floor(random() * count);
    const index = Math.min(count - 1, Math.max(0, rawIndex));
    const row = dictionary.entries[index];
    const key = direction === "id-bt" ? row.indonesian : row.toba_batak;
    const view = findEntry(direction, key);
    if (view) return view;
  }
  return null;
}

function stats() {
  const dictionary = loadDictionary();
  return {
    entries: dictionary.entries.length,
    batakKeys: dictionary.directions["bt-id"].map.size,
    indoKeys: dictionary.directions["id-bt"].map.size,
  };
}

function size() {
  return loadDictionary().entries.length;
}

module.exports = {
  normalize,
  loadDictionary,
  findEntry,
  entryJson,
  suggest,
  suggestFallback,
  pickRandomEntry,
  stats,
  size,
  parseCsv,
};
