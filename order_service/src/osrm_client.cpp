#include "osrm_client.hpp"

#include <curl/curl.h>
#include <nlohmann/json.hpp>

#include <sstream>
#include <stdexcept>
#include <string>

namespace {
size_t WriteCallback(void *contents, size_t size, size_t nmemb, void *userp) {
    auto *buffer = static_cast<std::string *>(userp);
    buffer->append(static_cast<char *>(contents), size * nmemb);
    return size * nmemb;
}
}

OSRMClient::OSRMClient(std::string base_url) : base_url_(std::move(base_url)) {}

RouteInfo OSRMClient::route(const std::vector<GeoPoint> &waypoints) const {
    if (waypoints.size() < 2) {
        throw std::runtime_error("Servono almeno due punti per calcolare il percorso");
    }

    std::ostringstream coords;
    for (size_t i = 0; i < waypoints.size(); ++i) {
        if (i > 0) {
            coords << ';';
        }
        coords << waypoints[i].lon << ',' << waypoints[i].lat;
    }

    std::string base = base_url_;
    if (!base.empty() && base.back() == '/') {
        base.pop_back();
    }

    std::string url = base + "/route/v1/driving/" + coords.str() +
                      "?overview=full&geometries=geojson";

    CURL *curl = curl_easy_init();
    if (!curl) {
        throw std::runtime_error("Impossibile inizializzare CURL");
    }

    std::string response;
    curl_easy_setopt(curl, CURLOPT_URL, url.c_str());
    curl_easy_setopt(curl, CURLOPT_WRITEFUNCTION, WriteCallback);
    curl_easy_setopt(curl, CURLOPT_WRITEDATA, &response);
    curl_easy_setopt(curl, CURLOPT_TIMEOUT, 15L);

    CURLcode res = curl_easy_perform(curl);
    curl_easy_cleanup(curl);

    if (res != CURLE_OK) {
        throw std::runtime_error("Errore chiamata OSRM: " + std::string(curl_easy_strerror(res)));
    }

    auto json = nlohmann::json::parse(response);
    if (!json.contains("routes") || json["routes"].empty()) {
        throw std::runtime_error("Risposta OSRM senza percorso");
    }

    const auto &route = json["routes"][0];
    RouteInfo info;
    info.distance_m = route.value("distance", 0.0);
    info.duration_s = route.value("duration", 0.0);

    if (route.contains("geometry")) {
        const auto &geometry = route["geometry"];
        if (geometry.contains("coordinates")) {
            for (const auto &point : geometry["coordinates"]) {
                if (point.size() < 2) {
                    continue;
                }
                GeoPoint gp{point[1].get<double>(), point[0].get<double>()};
                info.path.push_back(gp);
            }
        }
    }

    return info;
}
