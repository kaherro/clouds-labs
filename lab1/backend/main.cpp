#include "crow.h"
#include <nlohmann/json.hpp>
#include <pqxx/pqxx>

#include <chrono>
#include <cstdlib>
#include <fstream>
#include <sstream>
#include <string>
#include <thread>

using json = nlohmann::json;

#ifndef FRONTEND_DIR
#define FRONTEND_DIR "../frontend"
#endif

namespace {

std::string env(const char* key, const char* fallback) {
    const char* value = std::getenv(key);
    return (value && *value) ? std::string(value) : std::string(fallback);
}

struct Config {
    std::string db_host = env("DB_HOST", "127.0.0.1");
    std::string db_port = env("DB_PORT", "5433");
    std::string db_name = env("DB_NAME", "wishlist");
    std::string db_user = env("DB_USER", "wishlist");
    std::string db_password = env("DB_PASSWORD", "wishlist");
    std::string instance_id = env("INSTANCE_ID", "backend-1");
    int app_port = std::stoi(env("APP_PORT", "8080"));

    std::string conn_string() const {
        return "host=" + db_host + " port=" + db_port + " dbname=" + db_name +
               " user=" + db_user + " password=" + db_password;
    }
};

const Config kConfig;

struct InstanceHeader {
    struct context {};
    void before_handle(crow::request&, crow::response&, context&) {}
    void after_handle(crow::request&, crow::response& res, context&) {
        res.set_header("X-Instance-Id", kConfig.instance_id);
    }
};

void init_db() {
    for (int attempt = 1; attempt <= 10; ++attempt) {
        try {
            pqxx::connection conn(kConfig.conn_string());
            pqxx::work txn(conn);
            txn.exec(
                "CREATE TABLE IF NOT EXISTS items ("
                "  id SERIAL PRIMARY KEY,"
                "  title TEXT NOT NULL,"
                "  url TEXT,"
                "  price NUMERIC(10,2),"
                "  note TEXT,"
                "  created_at TIMESTAMPTZ DEFAULT now()"
                ")");
            txn.commit();
            CROW_LOG_INFO << "database ready";
            return;
        } catch (const std::exception& e) {
            CROW_LOG_WARNING << "db not ready (attempt " << attempt << "): " << e.what();
            std::this_thread::sleep_for(std::chrono::seconds(1));
        }
    }
    throw std::runtime_error("could not connect to database");
}

json row_to_json(const pqxx::row& row) {
    json item;
    item["id"] = row["id"].as<int>();
    item["title"] = row["title"].as<std::string>();
    item["url"] = row["url"].is_null() ? json(nullptr) : json(row["url"].as<std::string>());
    item["price"] = row["price"].is_null() ? json(nullptr)
                                           : json(std::stod(row["price"].c_str()));
    item["note"] = row["note"].is_null() ? json(nullptr) : json(row["note"].as<std::string>());
    item["created_at"] = row["created_at"].as<std::string>();
    return item;
}

crow::response json_error(int code, const std::string& message) {
    crow::response res(code, json{{"error", message}}.dump());
    res.set_header("Content-Type", "application/json; charset=utf-8");
    return res;
}

crow::response serve_file(const std::string& name, const char* content_type) {
    std::ifstream file(std::string(FRONTEND_DIR) + "/" + name, std::ios::binary);
    if (!file) {
        return crow::response(404, "not found");
    }
    std::ostringstream buffer;
    buffer << file.rdbuf();
    crow::response res(200, buffer.str());
    res.set_header("Content-Type", content_type);
    return res;
}

constexpr const char* kJson = "application/json; charset=utf-8";

} 

int main() {
    init_db();
    crow::App<InstanceHeader> app;

    CROW_ROUTE(app, "/")([] { return serve_file("index.html", "text/html; charset=utf-8"); });
    CROW_ROUTE(app, "/style.css")([] { return serve_file("style.css", "text/css"); });
    CROW_ROUTE(app, "/script.js")([] { return serve_file("script.js", "application/javascript"); });
    
    CROW_ROUTE(app, "/api/health")([] {
        crow::response res(200, json{{"status", "ok"}, {"instance", kConfig.instance_id}}.dump());
        res.set_header("Content-Type", kJson);
        return res;
    });

    CROW_ROUTE(app, "/api/items").methods("GET"_method)([] {
        try {
            pqxx::connection conn(kConfig.conn_string());
            pqxx::work txn(conn);
            auto rows = txn.exec(
                "SELECT id, title, url, price, note, created_at"
                " FROM items ORDER BY id DESC");
            json items = json::array();
            for (const auto& row : rows) {
                items.push_back(row_to_json(row));
            }
            crow::response res(200, items.dump());
            res.set_header("Content-Type", kJson);
            return res;
        } catch (const std::exception& e) {
            return json_error(500, e.what());
        }
    });

    // POST /api/items — добавить запись.
    CROW_ROUTE(app, "/api/items").methods("POST"_method)([](const crow::request& req) {
        json body;
        try {
            body = json::parse(req.body);
        } catch (...) {
            return json_error(400, "invalid JSON body");
        }

        // title обязателен и не может быть пустым.
        if (!body.contains("title") || !body["title"].is_string() ||
            body["title"].get<std::string>().empty()) {
            return json_error(400, "title is required");
        }
        const std::string title = body["title"].get<std::string>();

        // price необязателен, но если задан - это число >= 0.
        bool has_price = body.contains("price") && !body["price"].is_null();
        std::string price_text;
        double price = 0.0;
        if (has_price) {
            if (!body["price"].is_number()) {
                return json_error(400, "price must be a number");
            }
            price = body["price"].get<double>();
            if (price < 0.0) {
                return json_error(400, "price must be >= 0");
            }
            price_text = std::to_string(price);
        }

        const bool has_url = body.contains("url") && body["url"].is_string() &&
                             !body["url"].get<std::string>().empty();
        const bool has_note = body.contains("note") && body["note"].is_string() &&
                              !body["note"].get<std::string>().empty();
        const std::string url = has_url ? body["url"].get<std::string>() : "";
        const std::string note = has_note ? body["note"].get<std::string>() : "";

        try {
            pqxx::connection conn(kConfig.conn_string());
            pqxx::work txn(conn);
            auto rows = txn.exec_params(
                "INSERT INTO items (title, url, price, note)"
                " VALUES ($1, $2, $3, $4)"
                " RETURNING id, title, url, price, note, created_at",
                title,
                has_url ? url.c_str() : nullptr,
                has_price ? price_text.c_str() : nullptr,
                has_note ? note.c_str() : nullptr);
            txn.commit();
            crow::response res(201, row_to_json(rows[0]).dump());
            res.set_header("Content-Type", kJson);
            return res;
        } catch (const std::exception& e) {
            return json_error(500, e.what());
        }
    });

    // DELETE /api/items/<id> — удалить запись.
    CROW_ROUTE(app, "/api/items/<int>").methods("DELETE"_method)([](int id) {
        try {
            pqxx::connection conn(kConfig.conn_string());
            pqxx::work txn(conn);
            auto rows = txn.exec_params("DELETE FROM items WHERE id = $1", id);
            txn.commit();
            if (rows.affected_rows() == 0) {
                return json_error(404, "item not found");
            }
            return crow::response(204);
        } catch (const std::exception& e) {
            return json_error(500, e.what());
        }
    });

    CROW_LOG_INFO << "server listening on http://0.0.0.0:" << kConfig.app_port;
    app.port(kConfig.app_port).multithreaded().run();
    return 0;
}
