#define _WIN32_WINNT 0x0A00
#define WINVER 0x0A00

#include "include/httplib.h"
#include "include/json.h"

#include <sqlite3.h>
#include <algorithm>
#include <cmath>
#include <iostream>
#include <string>

using json = nlohmann::json;

// Alustaa SQLite-tietokannan ja taulun
bool init_db(sqlite3* db) {
    const char* sql = R"(
        CREATE TABLE IF NOT EXISTS history (
            id INTEGER PRIMARY KEY AUTOINCREMENT,
            weight REAL NOT NULL,
            gender TEXT NOT NULL,
            volume_ml REAL NOT NULL,
            abv REAL NOT NULL,
            hours REAL NOT NULL,
            bac REAL NOT NULL,
            created_at DATETIME DEFAULT CURRENT_TIMESTAMP
        );
    )";

    char* err_msg = nullptr;
    if (sqlite3_exec(db, sql, nullptr, nullptr, &err_msg) != SQLITE_OK) {
        std::cerr << "SQLite-virhe: " << err_msg << std::endl;
        sqlite3_free(err_msg);
        return false;
    }
    return true;
}

int main() {
    sqlite3* db = nullptr;
    if (sqlite3_open("promille.db", &db) != SQLITE_OK) {
        std::cerr << "Tietokannan avaaminen epäonnistui!" << std::endl;
        return 1;
    }

    if (!init_db(db)) {
        sqlite3_close(db);
        return 1;
    }

    httplib::Server svr;

    // CORS-otsikot, jotta React voi kutsua rajapintaa
    svr.set_default_headers({
        {"Access-Control-Allow-Origin", "*"},
        {"Access-Control-Allow-Methods", "GET, POST, DELETE, OPTIONS"},
        {"Access-Control-Allow-Headers", "Content-Type"}
    });

    svr.Options(R"(.*)", [](const httplib::Request&, httplib::Response& res) {
        res.status = 204;
    });

    // POST /api/calculate: Laskee promillet ja tallentaa tuloksen SQLiteen
    svr.Post("/api/calculate", [db](const httplib::Request& req, httplib::Response& res) {
        try {
            auto body = json::parse(req.body);

            double weight = body.at("weight").get<double>();
            std::string gender = body.at("gender").get<std::string>();
            double volume_ml = body.at("volume_ml").get<double>();
            double abv = body.at("abv").get<double>();
            double hours = body.at("hours").get<double>();

            if (weight <= 0 || volume_ml < 0 || abv < 0 || hours < 0) {
                res.status = 400;
                res.set_content(R"({"error":"Virheelliset syötearvot"})", "application/json");
                return;
            }

            // Widmark-laskenta
            const double ethanol_density = 0.789;
            const double burn_rate = 0.15;
            double r = (gender == "female") ? 0.60 : 0.70;

            double alcohol_grams = volume_ml * (abv / 100.0) * ethanol_density;
            double peak_bac = alcohol_grams / (weight * r);
            double current_bac = std::max(0.0, peak_bac - (burn_rate * hours));
            double hours_to_sober = current_bac / burn_rate;

            // Pyöristys
            current_bac = std::round(current_bac * 100.0) / 100.0;
            peak_bac = std::round(peak_bac * 100.0) / 100.0;
            alcohol_grams = std::round(alcohol_grams * 10.0) / 10.0;
            hours_to_sober = std::round(hours_to_sober * 10.0) / 10.0;

            // Tallennus SQLiteen parametrisoidulla kyselyllä
            const char* insert_sql = R"(
                INSERT INTO history (weight, gender, volume_ml, abv, hours, bac)
                VALUES (?, ?, ?, ?, ?, ?);
            )";
            sqlite3_stmt* stmt = nullptr;
            sqlite3_prepare_v2(db, insert_sql, -1, &stmt, nullptr);
            sqlite3_bind_double(stmt, 1, weight);
            sqlite3_bind_text(stmt, 2, gender.c_str(), -1, SQLITE_TRANSIENT);
            sqlite3_bind_double(stmt, 3, volume_ml);
            sqlite3_bind_double(stmt, 4, abv);
            sqlite3_bind_double(stmt, 5, hours);
            sqlite3_bind_double(stmt, 6, current_bac);

            sqlite3_step(stmt);
            sqlite3_finalize(stmt);

            json response = {
                {"bac", current_bac},
                {"peak_bac", peak_bac},
                {"alcohol_grams", alcohol_grams},
                {"hours_to_sober", hours_to_sober}
            };

            res.set_content(response.dump(), "application/json");
        } catch (const std::exception& e) {
            res.status = 400;
            json err = {{"error", e.what()}};
            res.set_content(err.dump(), "application/json");
        }
    });

    // GET /api/history: Hakee 20 viimeisintä laskentaa tietokannasta
    svr.Get("/api/history", [db](const httplib::Request&, httplib::Response& res) {
        const char* query = R"(
            SELECT id, weight, gender, volume_ml, abv, hours, bac, created_at
            FROM history ORDER BY id DESC LIMIT 20;
        )";

        sqlite3_stmt* stmt = nullptr;
        sqlite3_prepare_v2(db, query, -1, &stmt, nullptr);

        json items = json::array();
        while (sqlite3_step(stmt) == SQLITE_ROW) {
            items.push_back({
                {"id", sqlite3_column_int(stmt, 0)},
                {"weight", sqlite3_column_double(stmt, 1)},
                {"gender", reinterpret_cast<const char*>(sqlite3_column_text(stmt, 2))},
                {"volume_ml", sqlite3_column_double(stmt, 3)},
                {"abv", sqlite3_column_double(stmt, 4)},
                {"hours", sqlite3_column_double(stmt, 5)},
                {"bac", sqlite3_column_double(stmt, 6)},
                {"created_at", reinterpret_cast<const char*>(sqlite3_column_text(stmt, 7))}
            });
        }
        sqlite3_finalize(stmt);

        res.set_content(items.dump(), "application/json");
    });

    std::cout << "C++ Backend käynnissä osoitteessa http://localhost:8080" << std::endl;
    svr.listen("127.0.0.1", 8080);

    sqlite3_close(db);
    return 0;
}