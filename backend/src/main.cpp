#include "../include/dictionary.hpp"
#include <httplib.h>
#include <json.hpp>

#include <algorithm>
#include <cctype>
#include <cerrno>
#include <cstdlib>
#include <filesystem>
#include <iostream>
#include <mutex>
#include <random>
#include <sstream>
#include <string>
#include <vector>

namespace {
using json = nlohmann::json;

std::string envOr(const char* name, const std::string& fallback) {
#ifdef _MSC_VER
    char* value = nullptr;
    std::size_t length = 0;
    if (_dupenv_s(&value, &length, name) == 0 && value) {
        std::string result(value);
        std::free(value);
        if (!result.empty()) return result;
    }
    return fallback;
#else
    const char* value = std::getenv(name);
    return value && *value ? value : fallback;
#endif
}

bool parsePort(const std::string& value, int& port) {
    if (value.empty() || !std::isdigit(static_cast<unsigned char>(value.front()))) return false;
    errno = 0;
    char* end = nullptr;
    const long parsed = std::strtol(value.c_str(), &end, 10);
    if (errno != 0 || end == value.c_str() || *end != '\0') return false;
    if (parsed < 1 || parsed > 65535) return false;
    port = static_cast<int>(parsed);
    return true;
}

bool parsePositiveInt(const std::string& value, int& result) {
    if (value.empty() || !std::isdigit(static_cast<unsigned char>(value.front()))) return false;
    errno = 0;
    char* end = nullptr;
    const long parsed = std::strtol(value.c_str(), &end, 10);
    if (errno != 0 || end == value.c_str() || *end != '\0') return false;
    if (parsed < 1 || parsed > 1000000) return false;
    result = static_cast<int>(parsed);
    return true;
}

bool isDirection(const std::string& direction) {
    return direction == "id-bt" || direction == "bt-id";
}

std::string otherDirection(const std::string& direction) {
    return direction == "id-bt" ? "bt-id" : "id-bt";
}

std::string getQuery(const httplib::Request& request) {
    if (request.has_param("q")) return request.get_param_value("q");
    if (request.has_param("query")) return request.get_param_value("query");
    return "";
}

std::string getDirection(const httplib::Request& request) {
    if (request.has_param("dir")) return request.get_param_value("dir");
    if (request.has_param("direction")) return request.get_param_value("direction");
    return "bt-id";
}

void jsonResponse(httplib::Response& response, int status, const json& body) {
    response.status = status;
    response.set_content(body.dump(), "application/json; charset=utf-8");
    response.set_header("Cache-Control", "no-store");
}

void appendUnique(std::vector<std::string>& values, const std::string& value) {
    if (value.empty()) return;
    if (std::find(values.begin(), values.end(), value) == values.end())
        values.push_back(value);
}

struct GimmickRule {
    std::vector<std::string> triggers;
    const char* video;
    const char* audio;
    const char* caption;
};

const std::vector<GimmickRule>& gimmickRules() {
    static const std::vector<GimmickRule> rules = {
        {{"tulang"}, "/assets/easter_eggs/gif/tulang.mp4",
         "/assets/easter_eggs/audio/tulang.wav",
         "Tulang: panggilan untuk paman dalam keluarga Batak Toba."},
        {{"palsu", "mamorso"}, "/assets/easter_eggs/gif/mardua_holong.mp4",
         "/assets/easter_eggs/audio/mardua_holong.wav",
         "Mardua Holong (reff), media untuk kata palsu dan mamorso."},
        {{"hidup", "mangolu"}, "/assets/easter_eggs/gif/hidup_jokowi.mp4",
         "/assets/easter_eggs/audio/hidup_jokowi.wav",
         "Hidup: mangolu, media untuk kata hidup dan mangolu."},
    };
    return rules;
}

void attachGimmick(json& result, const std::string& key, const std::string& translation) {
    std::vector<std::string> values;
    appendUnique(values, normalize(key));
    std::istringstream stream(translation);
    std::string part;
    while (std::getline(stream, part, ';')) appendUnique(values, normalize(part));

    for (const auto& rule : gimmickRules()) {
        for (const auto& trigger : rule.triggers) {
            if (std::find(values.begin(), values.end(), trigger) != values.end()) {
                result["gimmick"] = {
                    {"video", rule.video},
                    {"audio", rule.audio},
                    {"keterangan", rule.caption},
                };
                return;
            }
        }
    }
}

json entryJson(const EntryView& view, const std::string& direction) {
    const DictionaryEntry& entry = *view.entry;
    json matches = json::array();
    json meanings = json::array();
    json usage = json::array();
    json partsOfSpeech = json::array();
    json rowNumbers = json::array();
    std::vector<std::string> meaningValues;
    std::vector<std::string> usageValues;
    std::vector<std::string> partValues;

    for (const DictionaryEntry* match : view.matches) {
        matches.push_back({{"no", match->no}, {"indonesian", match->indonesian},
                           {"toba_batak", match->toba_batak}, {"kelas_kata", match->kelas_kata},
                           {"makna", match->makna}, {"penggunaan", match->penggunaan}});
        appendUnique(meaningValues, match->makna);
        appendUnique(usageValues, match->penggunaan);
        appendUnique(partValues, match->kelas_kata);
        rowNumbers.push_back(match->no);
    }
    for (const auto& value : meaningValues) meanings.push_back(value);
    for (const auto& value : usageValues) usage.push_back(value);
    for (const auto& value : partValues) partsOfSpeech.push_back(value);

    json result = {
        {"key", view.key},
        {"translation", view.translation},
        {"dir", direction},
        {"kelas", view.part_of_speech},
        {"kelas_kata", entry.kelas_kata},
        {"kelasKataList", partsOfSpeech},
        {"makna", entry.makna},
        {"maknaList", meanings},
        {"penggunaan", entry.penggunaan},
        {"penggunaanList", usage},
        {"matches", matches},
        {"contoh", ""},
        {"artiAlternatif", view.batak_alternatives},
        {"no", entry.no},
        {"nomorBaris", rowNumbers}
    };
    attachGimmick(result, view.key, view.translation);
    return result;
}

void addSecurityHeaders(httplib::Response& response) {
    response.set_header("X-Content-Type-Options", "nosniff");
    response.set_header("Referrer-Policy", "strict-origin-when-cross-origin");
    response.set_header("X-Frame-Options", "DENY");
    response.set_header("Permissions-Policy", "camera=(), microphone=(), geolocation=()");
    response.set_header(
        "Content-Security-Policy",
        "default-src 'self'; img-src 'self' data:; media-src 'self'; "
        "style-src 'self' https://fonts.googleapis.com; font-src https://fonts.gstatic.com; "
        "script-src 'self'; connect-src 'self'; object-src 'none'; base-uri 'none'; "
        "form-action 'self'; frame-ancestors 'none'");
}
}  // namespace

int main() {
    const std::string csvPath = envOr("KAMUS_CSV", "data/toba_batak_dengan_keterangan-v2.csv");
    const std::filesystem::path frontendRoot = envOr("KAMUS_FRONTEND", "frontend");
    const std::string host = envOr("KAMUS_HOST", "127.0.0.1");
    const std::string portText = envOr("KAMUS_PORT", "8080");

    int port = 0;
    if (!parsePort(portText, port)) {
        std::cerr << "KAMUS_PORT tidak valid: " << portText << " (gunakan angka 1-65535)" << std::endl;
        return 1;
    }
    if (!std::filesystem::is_directory(frontendRoot)) {
        std::cerr << "Frontend directory not found: " << frontendRoot << std::endl;
        return 1;
    }

    Dictionary dictionary;
    std::string error;
    if (!dictionary.load(csvPath, error)) {
        std::cerr << error << std::endl;
        return 1;
    }
    std::cout << "Loaded " << dictionary.size() << " entries from " << csvPath << std::endl;

    httplib::Server server;
    server.set_payload_max_length(1024 * 1024);

    server.set_post_routing_handler([](const httplib::Request& request, httplib::Response& response) {
        addSecurityHeaders(response);
        if (!response.has_header("Cache-Control")) {
            if (request.path.rfind("/assets/", 0) == 0) {
                response.set_header("Cache-Control", "public, max-age=86400");
            } else if (request.path.rfind("/css/", 0) == 0 || request.path.rfind("/js/", 0) == 0) {
                response.set_header("Cache-Control", "no-cache");
            } else {
                response.set_header("Cache-Control", "no-cache");
            }
        }
    });

    server.Get("/api/health", [&](const httplib::Request&, httplib::Response& response) {
        jsonResponse(response, 200, {{"ok", true}, {"entries", dictionary.size()}});
    });

    server.Get("/api/stats", [&](const httplib::Request&, httplib::Response& response) {
        jsonResponse(response, 200, {
            {"ok", true},
            {"entries", dictionary.size()},
            {"batakKeys", dictionary.batakKeyCount()},
            {"indoKeys", dictionary.indoKeyCount()},
        });
    });

    server.Get("/api/search", [&](const httplib::Request& request, httplib::Response& response) {
        const std::string query = getQuery(request);
        const std::string direction = getDirection(request);
        if (!isDirection(direction)) {
            jsonResponse(response, 400, {{"error", "dir harus bernilai 'id-bt' atau 'bt-id'"}});
            return;
        }
        if (query.size() > 200) {
            jsonResponse(response, 400, {{"error", "Parameter q maksimal 200 karakter"}});
            return;
        }
        if (normalize(query).empty()) {
            jsonResponse(response, 400, {{"error", "Parameter q wajib diisi (maksimal 200 karakter)"}});
            return;
        }

        EntryView entry;
        if (dictionary.find(query, direction, entry)) {
            jsonResponse(response, 200, entryJson(entry, direction));
            return;
        }

        json body = {
            {"error", "Kosakata tidak ditemukan"},
            {"query", query},
            {"suggestions", dictionary.suggestFallback(query, direction, 5)},
        };
        const std::string opposite = otherDirection(direction);
        EntryView oppositeEntry;
        if (dictionary.find(query, opposite, oppositeEntry)) {
            body["otherDirection"] = {{"dir", opposite}, {"key", oppositeEntry.key}};
        }
        jsonResponse(response, 404, body);
    });

    server.Get("/api/suggest", [&](const httplib::Request& request, httplib::Response& response) {
        const std::string query = getQuery(request);
        const std::string direction = getDirection(request);
        if (!isDirection(direction)) {
            jsonResponse(response, 400, {{"error", "dir harus bernilai 'id-bt' atau 'bt-id'"}});
            return;
        }
        if (query.size() > 200) {
            jsonResponse(response, 400, {{"error", "Parameter q maksimal 200 karakter"}});
            return;
        }
        int limit = 6;
        if (request.has_param("limit")) {
            const std::string limitText = request.get_param_value("limit");
            if (!parsePositiveInt(limitText, limit) || limit < 1 || limit > 20) {
                jsonResponse(response, 400, {{"error", "limit harus berupa angka antara 1 dan 20"}});
                return;
            }
        }
        const auto suggestions = dictionary.suggest(query, direction, static_cast<std::size_t>(limit));
        jsonResponse(response, 200, {{"suggestions", suggestions}});
    });

    server.Get("/api/random", [&](const httplib::Request& request, httplib::Response& response) {
        const std::string direction = getDirection(request);
        if (!isDirection(direction)) {
            jsonResponse(response, 400, {{"error", "dir harus bernilai 'id-bt' atau 'bt-id'"}});
            return;
        }
        if (dictionary.empty()) {
            jsonResponse(response, 404, {{"error", "Kamus masih kosong"}});
            return;
        }
        thread_local std::mt19937 rng(std::random_device{}());
        std::uniform_int_distribution<std::size_t> pick(0, dictionary.size() - 1);
        EntryView entry;
        for (int attempt = 0; attempt < 5; ++attempt) {
            if (dictionary.entryAt(pick(rng), direction, entry)) {
                jsonResponse(response, 200, entryJson(entry, direction));
                return;
            }
        }
        jsonResponse(response, 500, {{"error", "Gagal memilih lema acak"}});
    });

    // Unknown API endpoints stay JSON instead of falling through to static files.
    server.Get(R"(/api/.*)", [](const httplib::Request&, httplib::Response& response) {
        jsonResponse(response, 404, {{"error", "Endpoint API tidak ditemukan"}});
    });
    const auto methodNotAllowed = [](const httplib::Request&, httplib::Response& response) {
        jsonResponse(response, 405, {{"error", "Metode tidak didukung untuk endpoint API ini"}});
    };
    server.Post(R"(/api/.*)", methodNotAllowed);
    server.Put(R"(/api/.*)", methodNotAllowed);
    server.Patch(R"(/api/.*)", methodNotAllowed);
    server.Delete(R"(/api/.*)", methodNotAllowed);

    // cpp-httplib validates the requested path and only serves files below this root.
    if (!server.set_mount_point("/", std::filesystem::weakly_canonical(frontendRoot).string())) {
        std::cerr << "Failed to mount frontend directory: " << frontendRoot << std::endl;
        return 1;
    }

    std::mutex logMutex;
    server.set_logger([&](const httplib::Request& request, const httplib::Response& response) {
        std::lock_guard<std::mutex> lock(logMutex);
        std::cout << request.method << ' ' << request.path << " -> " << response.status << std::endl;
    });

    std::cout << "Server listening at http://" << host << ':' << port << std::endl;
    if (!server.listen(host, port)) {
        std::cerr << "Failed to start HTTP server" << std::endl;
        return 1;
    }
    return 0;
}
