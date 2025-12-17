#pragma once

#include <string>
#include <vector>

struct GeoPoint {
    double lat;
    double lon;
};

struct RouteInfo {
    double distance_m = 0.0;
    double duration_s = 0.0;
    std::vector<GeoPoint> path;
};

class OSRMClient {
  public:
    explicit OSRMClient(std::string base_url);

    RouteInfo route(const std::vector<GeoPoint> &waypoints) const;

  private:
    std::string base_url_;
};
