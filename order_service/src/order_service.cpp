#include "assignment_engine.hpp"
#include "data_access.hpp"
#include "highlight_client.hpp"
#include "httplib.h"
#include "osrm_client.hpp"

#include <nlohmann/json.hpp>

#include <cstdlib>
#include <iostream>
#include <sstream>
#include <string>

namespace {
std::string env_or(const char *key, const std::string &fallback) {
    const char *value = std::getenv(key);
    return value ? std::string(value) : fallback;
}

std::string build_conninfo(const std::string &host,
                           const std::string &port,
                           const std::string &dbname,
                           const std::string &user,
                           const std::string &password) {
    std::ostringstream oss;
    oss << "host=" << host << ' '
        << "port=" << port << ' '
        << "dbname=" << dbname << ' '
        << "user=" << user << ' '
        << "password=" << password;
    return oss.str();
}
}

int main() {
    const std::string db_host = env_or("DB_HOST", "localhost");
    const std::string db_port = env_or("DB_PORT", "5432");
    const std::string db_name = env_or("DB_NAME", "delivery");
    const std::string db_user = env_or("DB_USER", "delivery");
    const std::string db_password = env_or("DB_PASSWORD", "delivery");
    const std::string osrm_url = env_or("OSRM_URL", "http://localhost:5000");
    const std::string frontend_url = env_or("FRONTEND_URL", "http://localhost:5000");

    DataAccess data_access(build_conninfo(db_host, db_port, db_name, db_user, db_password));
    OSRMClient osrm_client(osrm_url);
    HighlightClient highlight_client(frontend_url);
    AssignmentEngine assignment_engine;

    httplib::Server server;

    server.Get("/healthz", [](const httplib::Request &, httplib::Response &res) {
        res.status = 200;
        res.set_content(R"({"status":"ok"})", "application/json");
    });

    server.Post("/assign_order", [&](const httplib::Request &req, httplib::Response &res) {
        try {
            if (req.body.empty()) {
                res.status = 400;
                res.set_content(R"({"error":"body mancante"})", "application/json");
                return;
            }

            auto body = nlohmann::json::parse(req.body);
            long order_id = body.value("order_id", 0L);
            long restaurant_id = body.value("restaurant_id", 0L);
            double customer_lat = body.value("customer_lat", 0.0);
            double customer_lon = body.value("customer_lon", 0.0);

            if (order_id == 0 || restaurant_id == 0) {
                res.status = 400;
                res.set_content(R"({"error":"order_id e restaurant_id richiesti"})",
                                 "application/json");
                return;
            }

            auto restaurant = data_access.getRestaurant(restaurant_id);
            if (!restaurant) {
                res.status = 404;
                res.set_content(R"({"error":"ristorante non trovato"})", "application/json");
                return;
            }

            auto drivers = data_access.getAvailableDrivers(restaurant->zone_id);
            if (drivers.empty()) {
                res.status = 409;
                res.set_content(R"({"error":"nessun driver disponibile"})", "application/json");
                return;
            }

            GeoPoint customer{customer_lat, customer_lon};
            auto decision = assignment_engine.chooseBestDriver(drivers, *restaurant, customer, osrm_client);
            if (!decision) {
                res.status = 503;
                res.set_content(R"({"error":"impossibile calcolare percorso"})", "application/json");
                return;
            }

            data_access.recordAssignment(decision->driver,
                                         order_id,
                                         restaurant->id,
                                         GeoPoint{restaurant->lat, restaurant->lon},
                                         customer);

            try {
                highlight_client.sendHighlight(decision->driver.id, decision->route.path);
            } catch (const std::exception &ex) {
                std::cerr << "Errore highlight: " << ex.what() << std::endl;
            }

            nlohmann::json payload;
            payload["driver_id"] = decision->driver.id;
            payload["driver_name"] = decision->driver.name;
            payload["eta_minutes"] = decision->route.duration_s / 60.0;
            payload["distance_km"] = decision->route.distance_m / 1000.0;
            payload["order_id"] = order_id;

            res.status = 200;
            res.set_content(payload.dump(), "application/json");
        } catch (const std::exception &ex) {
            std::cerr << "Errore assegnamento: " << ex.what() << std::endl;
            res.status = 500;
            res.set_content(R"({"error":"errore interno"})", "application/json");
        }
    });

    std::cout << "Order service avviato su 0.0.0.0:8081" << std::endl;
    server.listen("0.0.0.0", 8081);
    return 0;
}
