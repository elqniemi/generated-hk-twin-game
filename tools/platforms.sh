#!/bin/bash
set -eu
cd raw
ogr2ogr -overwrite -f GPKG indoor.gpkg 78665/*.gdb PedestrianRoute PedRouteRelFloorPoly PedRouteRelTerminalPoly
ogr2ogr -overwrite -f GPKG station.gpkg indoor.gpkg -dialect SQLite -sql 'SELECT p.*, t.EnglishName AS terminal_name_en, f.FloorPolyID AS floor_polygon_id FROM PedestrianRoute p LEFT JOIN PedRouteRelTerminalPoly t ON p.TerminalID=t.TerminalID LEFT JOIN PedRouteRelFloorPoly f ON p.FloorID=f.FloorID GROUP BY p.OBJECTID' -nln indoor_pedestrian_route
/usr/bin/python3 "${NETWEEVIL:-$HOME/netweevil}/scripts/build_hong_kong_mtr_platform_join.py" --downloads maps --indoor-network station.gpkg --mtr-lines mtr_lines_and_stations.csv --output-dir join
