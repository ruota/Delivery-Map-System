#include "data_access.hpp"

#include <pqxx/pqxx>

DataAccess::DataAccess(std::string conninfo) : conninfo_(std::move(conninfo)) {}

std::optional<Restaurant> DataAccess::getRestaurant(long restaurant_id) const {
    pqxx::connection conn(conninfo_);
    pqxx::work txn(conn);

    auto result = txn.exec_params(
        "SELECT id, zone_id, name, lat, lon FROM restaurants WHERE id = $1",
        restaurant_id);

    if (result.empty()) {
        return std::nullopt;
    }

    Restaurant r{};
    r.id = result[0][0].as<long>();
    r.zone_id = result[0][1].as<int>();
    r.name = result[0][2].as<std::string>();
    r.lat = result[0][3].as<double>();
    r.lon = result[0][4].as<double>();

    return r;
}

std::vector<Driver> DataAccess::getAvailableDrivers(int zone_id) const {
    pqxx::connection conn(conninfo_);
    pqxx::work txn(conn);

    auto result = txn.exec_params(
        "SELECT id, zone_id, name, last_lat, last_lon, is_available "
        "FROM drivers WHERE zone_id = $1 AND is_available = TRUE ORDER BY updated_at ASC",
        zone_id);

    std::vector<Driver> drivers;
    drivers.reserve(result.size());
    for (const auto &row : result) {
        Driver d{};
        d.id = row[0].as<long>();
        d.zone_id = row[1].as<int>();
        d.name = row[2].as<std::string>("Driver");
        d.lat = row[3].as<double>();
        d.lon = row[4].as<double>();
        d.is_available = row[5].as<bool>();
        drivers.push_back(d);
    }

    return drivers;
}

void DataAccess::recordAssignment(const Driver &driver,
                                  long order_id,
                                  long restaurant_id,
                                  const GeoPoint &restaurant,
                                  const GeoPoint &customer) const {
    pqxx::connection conn(conninfo_);
    pqxx::work txn(conn);

    txn.exec_params(
        "UPDATE drivers SET is_available = FALSE, last_lat = $1, last_lon = $2, updated_at = NOW() "
        "WHERE id = $3",
        customer.lat,
        customer.lon,
        driver.id);

    txn.exec_params(
        "INSERT INTO driver_stops(driver_id, zone_id, seq, type, restaurant_id, order_id, lat, lon) "
        "VALUES ($1, $2, 1, 0, $3, $4, $5, $6)",
        driver.id,
        driver.zone_id,
        restaurant_id,
        order_id,
        restaurant.lat,
        restaurant.lon);

    txn.exec_params(
        "INSERT INTO driver_stops(driver_id, zone_id, seq, type, restaurant_id, order_id, lat, lon) "
        "VALUES ($1, $2, 2, 1, $3, $4, $5, $6)",
        driver.id,
        driver.zone_id,
        restaurant_id,
        order_id,
        customer.lat,
        customer.lon);

    txn.commit();
}
