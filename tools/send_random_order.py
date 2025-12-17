#!/usr/bin/env python3
"""
Send a random order to the /assign_order API.
- Restaurant ID picked from a known list (default 1,2,3)
- Customer location generated randomly within the Milan demo bounding box
- Order ID derived from the current time to avoid collisions
"""
import os
import random
import time
import requests

API_URL = os.environ.get("ASSIGN_URL", "http://localhost:8081/assign_order")
RESTAURANT_IDS = [int(x) for x in os.environ.get("RESTAURANT_IDS", "19,20,21").split(",") if x]

# Bounding box matching the sample Milan seed data
MIN_LAT, MAX_LAT = 45.43, 45.49
MIN_LON, MAX_LON = 9.16, 9.21


def random_point():
    lat = random.uniform(MIN_LAT, MAX_LAT)
    lon = random.uniform(MIN_LON, MAX_LON)
    return lat, lon


def main():
    if not RESTAURANT_IDS:
        print("No restaurant_id configured")
        return

    order_id = int(time.time())  # simple timestamp-based id
    restaurant_id = random.choice(RESTAURANT_IDS)
    customer_lat, customer_lon = random_point()

    payload = {
        "order_id": order_id,
        "restaurant_id": restaurant_id,
        "customer_lat": customer_lat,
        "customer_lon": customer_lon,
    }

    print(f"Sending order {payload} to {API_URL}")
    resp = requests.post(API_URL, json=payload, timeout=10)
    print(f"Status: {resp.status_code}")
    try:
        print(resp.json())
    except Exception:
        print(resp.text)


if __name__ == "__main__":
    main()
