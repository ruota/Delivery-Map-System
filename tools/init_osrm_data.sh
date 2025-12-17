#!/usr/bin/env bash
set -e

mkdir -p ../osrm-data
cd ../osrm-data

echo "Downloading Lombardy OSM extract..."
wget https://download.geofabrik.de/europe/italy/lombardia-latest.osm.pbf

echo "OSRM data ready in osrm-data/"
