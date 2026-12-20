// Pembungkus handler HTTP untuk Vercel Functions.
"use strict";

const api = require("./api");

const SECURITY_HEADERS = {
  "X-Content-Type-Options": "nosniff",
  "Referrer-Policy": "strict-origin-when-cross-origin",
  "X-Frame-Options": "DENY",
  "Permissions-Policy": "camera=(), microphone=(), geolocation=()",
  "Content-Security-Policy":
    "default-src 'self'; img-src 'self' data:; media-src 'self'; style-src 'self' https://fonts.googleapis.com; font-src https://fonts.gstatic.com; script-src 'self'; connect-src 'self'; object-src 'none'; base-uri 'none'; form-action 'self'; frame-ancestors 'none'",
};

// nlohmann::json di backend C++ mengurutkan key objek secara alfabetis.
function sortDeep(value) {
  if (Array.isArray(value)) return value.map(sortDeep);
  if (value && typeof value === "object") {
    const sorted = {};
    for (const key of Object.keys(value).sort()) {
      sorted[key] = sortDeep(value[key]);
    }
    return sorted;
  }
  return value;
}

function sendJson(req, res, status, body) {
  const payload = Buffer.from(JSON.stringify(sortDeep(body)), "utf8");
  res.statusCode = status;
  for (const [name, value] of Object.entries(SECURITY_HEADERS)) {
    res.setHeader(name, value);
  }
  res.setHeader("Content-Type", "application/json; charset=utf-8");
  res.setHeader("Cache-Control", "no-store");
  if (req.method === "HEAD") {
    res.end();
    return;
  }
  res.end(payload);
}

function readParams(req) {
  const url = new URL(req.url || "/", "http://localhost");
  return url.searchParams;
}

function endpoint(handler) {
  return (req, res) => {
    if (req.method !== "GET" && req.method !== "HEAD") {
      sendJson(req, res, 405, {
        error: "Metode tidak didukung untuk endpoint API ini",
      });
      return;
    }
    try {
      const result = handler(readParams(req));
      sendJson(req, res, result.status, result.body);
    } catch (error) {
      console.error("Kamus API error:", error);
      sendJson(req, res, 500, {
        error: "Terjadi kesalahan pada server kamus",
      });
    }
  };
}

function notFound(req, res) {
  if (req.method !== "GET" && req.method !== "HEAD") {
    sendJson(req, res, 405, {
      error: "Metode tidak didukung untuk endpoint API ini",
    });
    return;
  }
  sendJson(req, res, 404, { error: "Endpoint API tidak ditemukan" });
}

module.exports = {
  endpoint,
  notFound,
  handlers: {
    health: endpoint(api.health),
    stats: endpoint(api.stats),
    search: endpoint(api.search),
    suggest: endpoint(api.suggest),
    random: endpoint(api.random),
  },
};
