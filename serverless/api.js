// Kontrak endpoint API yang sama dengan backend C++.
"use strict";

const kamus = require("./kamus");

function isDirection(value) {
  return value === "id-bt" || value === "bt-id";
}

function otherDirection(direction) {
  return direction === "id-bt" ? "bt-id" : "id-bt";
}

function getQuery(params) {
  if (params.has("q")) return params.get("q");
  if (params.has("query")) return params.get("query");
  return "";
}

function getDirection(params) {
  if (params.has("dir")) return params.get("dir");
  if (params.has("direction")) return params.get("direction");
  return "bt-id";
}

function byteLength(value) {
  return Buffer.byteLength(value, "utf8");
}

function health() {
  return { status: 200, body: { ok: true, entries: kamus.size() } };
}

function stats() {
  const summary = kamus.stats();
  return {
    status: 200,
    body: {
      ok: true,
      entries: summary.entries,
      batakKeys: summary.batakKeys,
      indoKeys: summary.indoKeys,
    },
  };
}

function search(params) {
  const query = getQuery(params);
  const direction = getDirection(params);
  if (!isDirection(direction)) {
    return {
      status: 400,
      body: { error: "dir harus bernilai 'id-bt' atau 'bt-id'" },
    };
  }
  if (byteLength(query) > 200) {
    return {
      status: 400,
      body: { error: "Parameter q maksimal 200 karakter" },
    };
  }
  if (kamus.normalize(query) === "") {
    return {
      status: 400,
      body: { error: "Parameter q wajib diisi (maksimal 200 karakter)" },
    };
  }

  const view = kamus.findEntry(direction, query);
  if (view) {
    return { status: 200, body: kamus.entryJson(view, direction) };
  }

  const body = {
    error: "Kosakata tidak ditemukan",
    query,
    suggestions: kamus.suggestFallback(direction, query, 5),
  };
  const opposite = otherDirection(direction);
  const oppositeView = kamus.findEntry(opposite, query);
  if (oppositeView) {
    body.otherDirection = { dir: opposite, key: oppositeView.key };
  }
  return { status: 404, body };
}

function parseLimit(raw) {
  if (!/^[0-9]+$/.test(raw)) return null;
  const parsed = Number(raw);
  if (!Number.isFinite(parsed) || parsed < 1 || parsed > 20) return null;
  return parsed;
}

function suggest(params) {
  const query = getQuery(params);
  const direction = getDirection(params);
  if (!isDirection(direction)) {
    return {
      status: 400,
      body: { error: "dir harus bernilai 'id-bt' atau 'bt-id'" },
    };
  }
  if (byteLength(query) > 200) {
    return {
      status: 400,
      body: { error: "Parameter q maksimal 200 karakter" },
    };
  }
  let limit = 6;
  if (params.has("limit")) {
    const parsed = parseLimit(params.get("limit"));
    if (parsed === null) {
      return {
        status: 400,
        body: { error: "limit harus berupa angka antara 1 dan 20" },
      };
    }
    limit = parsed;
  }
  return {
    status: 200,
    body: { suggestions: kamus.suggest(direction, query, limit) },
  };
}

function random(params) {
  const direction = getDirection(params);
  if (!isDirection(direction)) {
    return {
      status: 400,
      body: { error: "dir harus bernilai 'id-bt' atau 'bt-id'" },
    };
  }
  if (kamus.size() === 0) {
    return { status: 404, body: { error: "Kamus masih kosong" } };
  }
  const view = kamus.pickRandomEntry(direction);
  if (!view) {
    return { status: 500, body: { error: "Gagal memilih lema acak" } };
  }
  return { status: 200, body: kamus.entryJson(view, direction) };
}

module.exports = { health, stats, search, suggest, random };
