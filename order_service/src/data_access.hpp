#pragma once

#include <optional>
#include <string>
#include <vector>

#include "osrm_client.hpp"

struct Driver {
    long id;
    int zone_id;
    std::string name;
    double lat;
    double lon;
    bool is_available;
};

struct Restaurant {
    long id;
    int zone_id;
    std::string name;
    double lat;
    double lon;
};

class DataAccess {
  public:
    explicit DataAccess(std::string conninfo);

    std::optional<Restaurant> getRestaurant(long restaurant_id) const;
    std::vector<Driver> getAvailableDrivers(int zone_id) const;
    void recordAssignment(const Driver &driver,
                          long order_id,
                          long restaurant_id,
                          const GeoPoint &restaurant,
                          const GeoPoint &customer) const;

  private:
    std::string conninfo_;
};
