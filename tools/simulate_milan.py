#!/usr/bin/env python3
"""
Milano order generator.

- Reads restaurants from the DB (restaurants table) and reuses their real IDs.
- Generates customer locations inside a configurable radius around each restaurant.
- Sends orders to the /assign_order endpoint at randomized intervals.

Config via env:
  ASSIGN_URL        (default: http://localhost:8081/assign_order)
  DB_HOST, DB_PORT, DB_NAME, DB_USER, DB_PASSWORD
  ORDERS            number of orders to send (default 30; 0 = infinite)
  DELAY_MIN_S       minimum delay between orders (default 1)
  DELAY_MAX_S       maximum delay between orders (default 4)
  RADIUS_M          max distance from the restaurant in meters (default 2500)
"""
import math
import os
import random
import time
from typing import List, Tuple

import psycopg2
import requests


def env_int(name: str, default: int) -> int:
    try:
        return int(os.environ.get(name, default))
    except Exception:
        return default


def load_restaurants() -> List[Tuple[int, float, float, str]]:
    conninfo = {
        "dbname": os.environ.get("DB_NAME", "delivery"),
        "user": os.environ.get("DB_USER", "delivery"),
        "password": os.environ.get("DB_PASSWORD", "delivery"),
        "host": os.environ.get("DB_HOST", "localhost"),
        "port": os.environ.get("DB_PORT", "5432"),
    }
    rows: List[Tuple[int, float, float, str]] = []
    try:
        with psycopg2.connect(**conninfo) as conn:
            with conn.cursor() as cur:
                cur.execute("SELECT id, lat, lon, name FROM restaurants")
                for rid, lat, lon, name in cur.fetchall():
                    rows.append((rid, float(lat), float(lon), name or "Risto"))
    except Exception as ex:  # pragma: no cover - connection error
        print(f"[WARN] Unable to read restaurants from the DB: {ex}")
    return rows


def random_point_near(lat: float, lon: float, radius_m: float) -> Tuple[float, float]:
    # Offset in degrees approximating the Earth's curvature
    radius_deg_lat = radius_m / 111_000.0
    radius_deg_lon = radius_m / (111_000.0 * math.cos(math.radians(lat)))
    d_lat = random.uniform(-radius_deg_lat, radius_deg_lat)
    d_lon = random.uniform(-radius_deg_lon, radius_deg_lon)
    return lat + d_lat, lon + d_lon


def main():
    assign_url = os.environ.get("ASSIGN_URL", "http://localhost:8081/assign_order")
    orders_target = env_int("ORDERS", 30)  # 0 = infinite
    delay_min = env_int("DELAY_MIN_S", 1)
    delay_max = env_int("DELAY_MAX_S", 4)
    radius_m = float(env_int("RADIUS_M", 2500))

    restaurants = load_restaurants()
    if not restaurants:
        print("[ERR] No restaurants available in the DB. Seed the data before simulating.")
        return
    print(f"[INFO] Found {len(restaurants)} restaurants. Sending orders to {assign_url}")
    sent = 0
    while orders_target == 0 or sent < orders_target:
        rid, rlat, rlon, rname = random.choice(restaurants)
        clat, clon = random_point_near(rlat, rlon, radius_m)
        order_id = int(time.time() * 1000) + random.randint(0, 999)

        payload = {
            "order_id": order_id,
            "restaurant_id": rid,
            "customer_lat": clat,
            "customer_lon": clon,
        }

        print(f"[SEND] order_id={order_id} restaurant={rid}({rname}) customer=({clat:.5f},{clon:.5f})")
        try:
            resp = requests.post(assign_url, json=payload, timeout=10)
            print(f"[RESP] {resp.status_code} {resp.text}")
        except Exception as ex:
            print(f"[ERR] request failed: {ex}")

        sent += 1
        time.sleep(random.uniform(delay_min, delay_max))


if __name__ == "__main__":
    main()
