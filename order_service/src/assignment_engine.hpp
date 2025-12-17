#pragma once

#include <limits>
#include <optional>
#include <vector>

#include "data_access.hpp"
#include "osrm_client.hpp"

struct AssignmentDecision {
    bool success = false;
    Driver driver;
    RouteInfo route;
};

class AssignmentEngine {
  public:
    std::optional<AssignmentDecision> chooseBestDriver(
        const std::vector<Driver> &drivers,
        const Restaurant &restaurant,
        const GeoPoint &customer,
        OSRMClient &osrm) const {
        if (drivers.empty()) {
            return std::nullopt;
        }

        double best_duration = std::numeric_limits<double>::max();
        AssignmentDecision best{};

        for (const auto &driver : drivers) {
            try {
                std::vector<GeoPoint> waypoints = {
                    GeoPoint{driver.lat, driver.lon},
                    GeoPoint{restaurant.lat, restaurant.lon},
                    customer};
                auto route = osrm.route(waypoints);
                if (route.duration_s < best_duration) {
                    best_duration = route.duration_s;
                    best.success = true;
                    best.driver = driver;
                    best.route = route;
                }
            } catch (...) {
                continue;
            }
        }

        if (!best.success) {
            return std::nullopt;
        }

        return best;
    }
};
