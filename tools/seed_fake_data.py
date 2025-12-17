#!/usr/bin/env python
import psycopg2

DB_NAME = "delivery"
DB_USER = "delivery"
DB_PASSWORD = "delivery"
DB_HOST = "localhost"
DB_PORT = 5432

def main():
    conn = psycopg2.connect(
        dbname=DB_NAME,
        user=DB_USER,
        password=DB_PASSWORD,
        host=DB_HOST,
        port=DB_PORT
    )
    cur = conn.cursor()

    cur.execute("""
    CREATE TABLE IF NOT EXISTS zones (
        id SERIAL PRIMARY KEY,
        name TEXT NOT NULL,
        min_lat DOUBLE PRECISION NOT NULL,
        max_lat DOUBLE PRECISION NOT NULL,
        min_lon DOUBLE PRECISION NOT NULL,
        max_lon DOUBLE PRECISION NOT NULL
    );
    """)

    cur.execute("""
    CREATE TABLE IF NOT EXISTS restaurants (
        id BIGSERIAL PRIMARY KEY,
        name TEXT NOT NULL,
        lat DOUBLE PRECISION NOT NULL,
        lon DOUBLE PRECISION NOT NULL,
        zone_id INT NOT NULL REFERENCES zones(id)
    );
    """)

    cur.execute("""
    CREATE TABLE IF NOT EXISTS drivers (
        id BIGINT PRIMARY KEY,
        zone_id INT NOT NULL,
        name TEXT,
        last_lat DOUBLE PRECISION NOT NULL,
        last_lon DOUBLE PRECISION NOT NULL,
        is_available BOOLEAN NOT NULL DEFAULT TRUE,
        updated_at TIMESTAMP NOT NULL DEFAULT NOW()
    );
    """)

    cur.execute("""
    CREATE TABLE IF NOT EXISTS driver_stops (
        id BIGSERIAL PRIMARY KEY,
        driver_id BIGINT NOT NULL,
        zone_id INT NOT NULL,
        seq INT NOT NULL,
        type SMALLINT NOT NULL,
        restaurant_id BIGINT,
        order_id BIGINT,
        lat DOUBLE PRECISION NOT NULL,
        lon DOUBLE PRECISION NOT NULL,
        UNIQUE (driver_id, seq)
    );
    """)

    conn.commit()

    cur.execute("DELETE FROM driver_stops;")
    cur.execute("DELETE FROM drivers;")
    cur.execute("DELETE FROM restaurants;")
    cur.execute("DELETE FROM zones;")

    cur.execute("""
    INSERT INTO zones(name, min_lat, max_lat, min_lon, max_lon)
    VALUES ('Milano Centro', 45.43, 45.49, 9.16, 9.21)
    RETURNING id;
    """)
    zone_id = cur.fetchone()[0]

    restaurants = [
        ("Risto A", 45.465, 9.19),
        ("Risto B", 45.468, 9.20),
        ("Risto C", 45.462, 9.18),
    ]
    for name, lat, lon in restaurants:
        cur.execute(
            """
        INSERT INTO restaurants(name, lat, lon, zone_id)
        VALUES (%s, %s, %s, %s);
        """,
            (name, lat, lon, zone_id),
        )

    drivers = [
        (1, "Mario", 45.464211, 9.191383),
        (2, "Luigi", 45.47, 9.20),
        (3, "Peach", 45.49, 9.22),
        (4, "Yoshi", 45.454, 9.185),
        (5, "Toad", 45.475, 9.205),
        (6, "Daisy", 45.445, 9.175),
        (7, "Wario", 45.485, 9.195),
        (8, "Rosalina", 45.458, 9.212),
    ]
    for did, name, lat, lon in drivers:
        cur.execute(
            """
        INSERT INTO drivers(id, zone_id, name, last_lat, last_lon, is_available)
        VALUES (%s, %s, %s, %s, %s, TRUE);
        """,
            (did, zone_id, name, lat, lon),
        )

    conn.commit()
    cur.close()
    conn.close()
    print("Demo data inserted.")

if __name__ == "__main__":
    main()
