#include "highlight_client.hpp"

#include <curl/curl.h>
#include <nlohmann/json.hpp>

#include <stdexcept>
#include <string>

HighlightClient::HighlightClient(std::string base_url) : base_url_(std::move(base_url)) {}

void HighlightClient::sendHighlight(long driver_id, const std::vector<GeoPoint> &route) const {
    if (base_url_.empty()) {
        return;
    }

    nlohmann::json payload;
    payload["driver_id"] = driver_id;
    for (const auto &point : route) {
        payload["route"].push_back({{"lat", point.lat}, {"lon", point.lon}});
    }

    std::string url = base_url_;
    if (!url.empty() && url.back() == '/') {
        url.pop_back();
    }
    url += "/api/highlight";

    CURL *curl = curl_easy_init();
    if (!curl) {
        throw std::runtime_error("Impossibile inizializzare CURL per highlight");
    }

    std::string payload_str = payload.dump();
    struct curl_slist *headers = nullptr;
    headers = curl_slist_append(headers, "Content-Type: application/json");

    curl_easy_setopt(curl, CURLOPT_URL, url.c_str());
    curl_easy_setopt(curl, CURLOPT_HTTPHEADER, headers);
    curl_easy_setopt(curl, CURLOPT_POSTFIELDS, payload_str.c_str());
    curl_easy_setopt(curl, CURLOPT_TIMEOUT, 5L);

    CURLcode res = curl_easy_perform(curl);

    curl_slist_free_all(headers);
    curl_easy_cleanup(curl);

    if (res != CURLE_OK) {
        throw std::runtime_error("Errore chiamando frontend highlight");
    }
}
