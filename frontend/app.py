from flask import Flask, render_template, jsonify, request
import time

app = Flask(__name__)

drivers = {
    1: {"id": 1, "lat": 45.464211, "lon": 9.191383},
    2: {"id": 2, "lat": 45.47, "lon": 9.20},
    3: {"id": 3, "lat": 45.49, "lon": 9.22},
    4: {"id": 4, "lat": 45.454, "lon": 9.185},
    5: {"id": 5, "lat": 45.475, "lon": 9.205},
    6: {"id": 6, "lat": 45.445, "lon": 9.175},
    7: {"id": 7, "lat": 45.485, "lon": 9.195},
    8: {"id": 8, "lat": 45.458, "lon": 9.212},
}

current_highlight = None


@app.route("/")
def index():
    return render_template("index.html")


@app.route("/api/state")
def api_state():
    global current_highlight
    if current_highlight is not None and time.time() > current_highlight["expires_at"]:
        current_highlight = None

    return jsonify({
        "drivers": list(drivers.values()),
        "highlight": current_highlight,
    })


@app.route("/api/highlight", methods=["POST"])
def api_highlight():
    global current_highlight
    data = request.get_json()
    driver_id = data.get("driver_id")
    route = data.get("route", [])

    if driver_id not in drivers:
        return jsonify({"error": "driver_id non valido"}), 400

    current_highlight = {
        "driver_id": driver_id,
        "route": route,
        "expires_at": time.time() + 5.0,
    }
    return jsonify({"status": "ok"})


@app.route("/api/update_driver", methods=["POST"])
def api_update_driver():
    data = request.get_json()
    driver_id = data.get("driver_id")
    lat = data.get("lat")
    lon = data.get("lon")

    if driver_id is None or lat is None or lon is None:
        return jsonify({"error": "parametri mancanti"}), 400

    if driver_id not in drivers:
        drivers[driver_id] = {"id": driver_id, "lat": lat, "lon": lon}
    else:
        drivers[driver_id]["lat"] = lat
        drivers[driver_id]["lon"] = lon

    return jsonify({"status": "ok"})


if __name__ == "__main__":
    app.run(host="0.0.0.0", port=5000)
