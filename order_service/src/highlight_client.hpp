#pragma once

#include <string>
#include <vector>

#include "osrm_client.hpp"

class HighlightClient {
  public:
    explicit HighlightClient(std::string base_url);

    void sendHighlight(long driver_id, const std::vector<GeoPoint> &route) const;

  private:
    std::string base_url_;
};
