# DMS (Delivery Map System)

A Docker-orchestrated demo that assigns delivery orders to the fastest available driver using a C++ routing service, OSRM, Postgres, and a Flask + Leaflet frontend for live visualization. The stack is branded as DMS throughout the docs.

## Key Features
- **Responsive dispatch** – the C++ `order_service` evaluates driver→restaurant→customer journeys via OSRM and commits the chosen driver to Postgres.
- **Live UI feedback** – the Flask frontend pulls driver locations and highlights the selected driver for 5 seconds through the `/api/highlight` webhook.
- **Repeatable demo data** – helper scripts seed Milan-focused drivers/restaurants, simulate realistic orders, and produce random orders for quick experimentation.
- **Containerized stack** – Postgres, OSRM, the order service, and the frontend all run via `docker compose` for a one-command experience.

## Architecture Overview
- **Order service** (`order_service/src`): built with CMake + GCC, exposes `GET /healthz` and `POST /assign_order`, and depends on `libpqxx`, `libcurl`, `libssl`, and single-header dependencies in `third_party/`.
- **OSRM backend** (`osrm/osrm-backend`): serves routing data for Lombardy. The service computes routes with the MLD algorithm and listens on port 5000 in the compose network.
- **Postgres** (`postgres:16`): holds zones, restaurants, drivers, and driver stops. The schema is created/seeded by `tools/seed_fake_data.py`.
- **Frontend** (`frontend/`): Flask app rendering Leaflet tiles, polling `/api/state`, and receiving highlights via `/api/highlight`. It runs on port 5001 by default.
- **Tools** (`tools/`): utilities to bootstrap the stack, download OSRM data, seed the database, and send or simulate orders.

## Requirements
- Docker Engine + Compose plugin (`docker compose` or `docker-compose`).  
- Python 3 with `pip` (used by the seed/simulation scripts).  
- Internet connection to download Lombardy OSM data (`tools/init_osrm_data.sh`).  
- Ports 5000, 5001, 5000 (OSRM), 8081 (order service), and 5432 (Postgres) available on the host.

## Quickstart (recommended)
```bash
git clone https://github.com/your-org/delivery_system.git
cd delivery_system
./tools/bootstrap.sh
```

- Frontend: http://localhost:5001  
- Assignment API: `POST http://localhost:8081/assign_order`

The bootstrap script downloads the Lombardy OSM extract (if missing), builds the containers, waits for Postgres health, installs Python dependencies from `tools/requirements.txt`, and seeds the database with demo data.

## Manual Setup
If you prefer step-by-step control:

1. **Download OSRM data**
   ```bash
   cd tools
   ./init_osrm_data.sh
   ```
   This stores `lombardia-latest.osm.pbf` in `osrm-data/`, which OSRM mounts.
2. **Build and start the services**
   ```bash
   cd ..
   docker compose up --build -d
   ```
3. **Install Python helpers and seed the demo data**
   ```bash
   python -m pip install --user -r tools/requirements.txt
   python tools/seed_fake_data.py
   ```

## API Reference
### `GET /healthz`
- Responds with `200` and `{"status":"ok"}` when the order service is healthy.

### `POST /assign_order`
Accepts JSON payload:

```json
{
  "order_id": 1234,
  "restaurant_id": 1,
  "customer_lat": 45.49,
  "customer_lon": 9.22
}
```

Success response:
```json
{
  "driver_id": 2,
  "driver_name": "Luigi",
  "eta_minutes": 3.6,
  "distance_km": 1.4,
  "order_id": 1234
}
```

Error cases:
- `400`: missing `order_id` or `restaurant_id`.  
- `404`: restaurant not found.  
- `409`: no available drivers.  
- `503`: OSRM route could not be calculated.  
- `500`: unexpected internal error.

### Environment variables for `order_service`
| Variable | Default | Description |
|----------|---------|-------------|
| `DB_HOST` | `db` | Postgres hostname (compose service name). |
| `DB_PORT` | `5432` | Postgres port. |
| `DB_NAME` | `delivery` | Database name. |
| `DB_USER` | `delivery` | Database user. |
| `DB_PASSWORD` | `delivery` | Database password. |
| `OSRM_URL` | `http://osrm:5000` | OSRM host inside compose. |
| `FRONTEND_URL` | `http://frontend:5000` | Frontend host for highlight callbacks. |

## Tooling
- `tools/bootstrap.sh`: automates data download, container build/up, Postgres readiness check, dependency installation, and seeding.  
- `tools/init_osrm_data.sh`: downloads the Lombardy `.osm.pbf` from Geofabrik into `osrm-data/`. Run before OSRM needs to build indexes.  
- `tools/seed_fake_data.py`: recreates the schema (`zones`, `restaurants`, `drivers`, `driver_stops`) and inserts Milan-centered demo rows. Edit this file to customize the delivery zone, restaurants, or driver fleet.  
- `tools/send_random_order.py`: posts a single random order to `ASSIGN_URL` (default `http://localhost:8081/assign_order`). Override `ASSIGN_URL` or `RESTAURANT_IDS` via environment variables.  
- `tools/simulate_milan.py`: loads restaurants from Postgres and repeatedly sends arrival orders. Configure `ASSIGN_URL`, database credentials, `ORDERS` (0 = infinite), `DELAY_MIN_S`, `DELAY_MAX_S`, and `RADIUS_M` through environment variables.

## Frontend Notes
- The Flask/Leaflet UI polls `/api/state` for driver positions and highlight information.  
- The `/api/highlight` route accepts `driver_id` and `route` to flash the assigned driver for 5 seconds.  
- `/api/update_driver` allows updating or creating driver positions on the fly for testing.

## Development & Testing
- Build the C++ service with CMake (`mkdir build && cd build && cmake .. && make`).  
- The Dockerfile in `order_service/` mirrors this build and runs the produced binary on port `8081`.  
- The Postgres schema is defined and managed by `tools/seed_fake_data.py`; run it anytime you need to reset demo data.  
- Use `python tools/send_random_order.py` and `python tools/simulate_milan.py` to exercise the dispatch workflow without real orders.

## Notes
- `third_party/` contains the header-only `httplib.h` and `nlohmann/json.hpp` dependencies.  
- `osrm-data/` stores downloaded `.osm.pbf`, `.osrm`, `.osrm.mldgr`, and related binaries; keep it mounted to avoid re-downloading data.  
- Customize the frontend or seed data, rebuild the C++ service, and restart the compose stack to see changes reflected end-to-end.

## License
This project is DMS (Delivery Map System) and the MIT License is held by Alessio Lama. See `LICENSE` for details.
