#include "../include/dictionary.hpp"
#include "../third_party/httplib.h"
#include "../third_party/json.hpp"

#include <algorithm>
#include <cstdlib>
#include <filesystem>
#include <iostream>
#include <sstream>
#include <string>

namespace {
using json = nlohmann::json;

std::string envOr(const char* name, const std::string& fallback) {
    const char* value = std::getenv(name);
    return value && *value ? value : fallback;
}

bool hasValue(const std::string& values, const std::string& expected) {
    std::istringstream stream(values);
    std::string value;
    while (std::getline(stream, value, ';')) {
        if (normalize(value) == expected) return true;
    }
    return false;
}

std::string getQuery(const httplib::Request& request) {
    if (request.has_param("q")) return request.get_param_value("q");
    if (request.has_param("query")) return request.get_param_value("query");
    return "";
}

std::string getDirection(const httplib::Request& request) {
    return request.has_param("dir") ? request.get_param_value("dir") : "bt-id";
}

json entryJson(const EntryView& view) {
    const DictionaryEntry& entry = *view.entry;
    json matches = json::array();
    json meanings = json::array();
    json usage = json::array();
    json partsOfSpeech = json::array();
    json rowNumbers = json::array();
    for (const DictionaryEntry* match : view.matches) {
        matches.push_back({{"no", match->no}, {"indonesian", match->indonesian},
                           {"toba_batak", match->toba_batak}, {"kelas_kata", match->kelas_kata},
                           {"makna", match->makna}, {"penggunaan", match->penggunaan}});
        if (!match->makna.empty()) meanings.push_back(match->makna);
        if (!match->penggunaan.empty()) usage.push_back(match->penggunaan);
        if (std::find(partsOfSpeech.begin(), partsOfSpeech.end(), match->kelas_kata) == partsOfSpeech.end())
            partsOfSpeech.push_back(match->kelas_kata);
        rowNumbers.push_back(match->no);
    }
    json result = {
        {"key", view.key},
        {"translation", view.translation},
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

    // Check the key and each semicolon-separated translation in both directions.
    const std::string key = normalize(view.key);
    const std::string translation = normalize(view.translation);
    if (key == "tulang" || hasValue(translation, "tulang")) {
        result["gimmick"] = {
            {"video", "/assets/easter_eggs/gif/tulang.mp4"},
            {"audio", "/assets/easter_eggs/audio/tulang.wav"},
            {"keterangan", "Tulang - panggilan untuk paman dalam keluarga Batak Toba."}
        };
    } else if (key == "palsu" || key == "mamorso" ||
               hasValue(translation, "palsu") || hasValue(translation, "mamorso")) {
        result["gimmick"] = {
            {"video", "/assets/easter_eggs/gif/mardua_holong.mp4"},
            {"audio", "/assets/easter_eggs/audio/mardua_holong.wav"},
            {"keterangan", "Mardua Holong - reff."}
        };
    } else if (key == "hidup" || key == "mangolu" ||
               hasValue(translation, "hidup") || hasValue(translation, "mangolu")) {
        result["gimmick"] = {
            {"video", "/assets/easter_eggs/gif/hidup_jokowi.mp4"},
            {"audio", "/assets/easter_eggs/audio/hidup_jokowi.wav"},
            {"keterangan", "Hidup - mangolu."}
        };
    }
    return result;
}

void jsonResponse(httplib::Response& response, int status, const json& body) {
    response.status = status;
    response.set_content(body.dump(), "application/json; charset=utf-8");
    response.set_header("Cache-Control", "no-store");
}
}

int main() {
    const std::string csvPath = envOr("KAMUS_CSV", "data/toba_batak_dengan_keterangan-v2.csv");
    const std::filesystem::path frontendRoot = envOr("KAMUS_FRONTEND", "frontend");
    const std::string host = envOr("KAMUS_HOST", "127.0.0.1");
    const int port = std::max(1, std::min(65535, std::atoi(envOr("KAMUS_PORT", "8080").c_str())));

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

    server.Get("/api/health", [&](const httplib::Request&, httplib::Response& response) {
        jsonResponse(response, 200, {{"ok", true}, {"entries", dictionary.size()}});
    });

    server.Get("/api/search", [&](const httplib::Request& request, httplib::Response& response) {
        const std::string query = getQuery(request);
        const std::string direction = getDirection(request);
        if (direction != "id-bt" && direction != "bt-id") {
            jsonResponse(response, 400, {{"error", "dir harus bernilai 'id-bt' atau 'bt-id'"}});
            return;
        }
        if (query.empty() || query.size() > 200) {
            jsonResponse(response, 400, {{"error", "Parameter q wajib diisi (maksimal 200 karakter)"}});
            return;
        }
        EntryView entry;
        if (!dictionary.find(query, direction, entry)) {
            jsonResponse(response, 404, {{"error", "Kosakata tidak ditemukan"}});
            return;
        }
        jsonResponse(response, 200, entryJson(entry));
    });

    server.Get("/api/suggest", [&](const httplib::Request& request, httplib::Response& response) {
        const std::string query = getQuery(request);
        const std::string direction = getDirection(request);
        if (direction != "id-bt" && direction != "bt-id") {
            jsonResponse(response, 400, {{"error", "dir harus bernilai 'id-bt' atau 'bt-id'"}});
            return;
        }
        if (query.size() > 200) {
            jsonResponse(response, 400, {{"error", "Parameter q maksimal 200 karakter"}});
            return;
        }
        int limit = 6;
        if (request.has_param("limit")) {
            try { limit = std::stoi(request.get_param_value("limit")); }
            catch (...) { limit = -1; }
        }
        if (limit < 1 || limit > 20) {
            jsonResponse(response, 400, {{"error", "limit harus berupa angka antara 1 dan 20"}});
            return;
        }
        const auto suggestions = dictionary.suggest(query, direction, static_cast<std::size_t>(limit));
        jsonResponse(response, 200, {{"suggestions", suggestions}});
    });

    // Unknown API endpoints stay JSON instead of falling through to static files.
    server.Get(R"(/api/.*)", [](const httplib::Request&, httplib::Response& response) {
        jsonResponse(response, 404, {{"error", "Endpoint API tidak ditemukan"}});
    });

    // cpp-httplib validates the requested path and only serves files below this root.
    if (!server.set_mount_point("/", std::filesystem::weakly_canonical(frontendRoot).string())) {
        std::cerr << "Failed to mount frontend directory: " << frontendRoot << std::endl;
        return 1;
    }

    server.set_logger([](const httplib::Request& request, const httplib::Response& response) {
        std::cout << request.method << ' ' << request.path << " -> " << response.status << std::endl;
    });

    std::cout << "Server listening at http://" << host << ':' << port << std::endl;
    if (!server.listen(host, port)) {
        std::cerr << "Failed to start HTTP server" << std::endl;
        return 1;
    }
    return 0;
}
