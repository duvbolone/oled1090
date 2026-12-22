#include "readsb.h"

#include <fstream>

#include "earth.h"
#include "nlohmann/json.hpp"
#include "portable-file-dialogs.h"

using json = nlohmann::json;

AC_STATUS ReadsbBackend::get_nearest_ac(std::vector<Aircraft>* nearest_ac) {
  std::ifstream f(path);
  if (!f.good()) {
    std::cerr << "ERROR from readsb: file stream is bad for " << path
              << std::endl;
    return BACKEND_DOWN;
  }

  json json_data;
  json all_aircraft;
  try {
    json_data = json::parse(f);
    all_aircraft = json_data["aircraft"];
  } catch (const std::exception& ex) {
    std::cerr << "ERROR from readsb aircraft.json: " << ex.what() << std::endl;
    return BACKEND_DOWN;
  } catch (...) {
    pfd::message("readsb aircraft.json error",
                 "Unknown exception occured, even though it should have been "
                 "caught. Hmmm.",
                 pfd::choice::ok, pfd::icon::error);
    std::cerr << "ERROR from readsb aircraft.json: Unknown exception occured."
              << std::endl;
    return BACKEND_DOWN;
  }

  f.close();

  for (json ac : all_aircraft) {
    Aircraft new_ac;
    try {
      if (ac["lat"].is_number() && ac["lon"].is_number() &&
          ac["alt_baro"].is_number()) {
        if (ac["seen_pos"].is_number()) {
          if (ac["seen_pos"] > 15) {
            continue;
          }
        } else {
          continue;
        }

        double distance = great_circle_distance(static_cast<double>(ac["lat"]),
                                                static_cast<double>(ac["lon"]),
                                                ref_lat, ref_lon);
        double altitude_km = (static_cast<double>(ac["alt_baro"])) * 0.0003048;
        double actual_distance =
            std::sqrt((distance * distance) + (altitude_km * altitude_km));

        if (actual_distance > threshold_km) {
          continue;
        }

        new_ac.distance = actual_distance;
      } else {
        continue;
      }

      if (ac["hex"].is_string()) new_ac.hex = ac["hex"];

      if (ac["flight"].is_string()) {
        new_ac.callsign = ac["flight"];
      } else if (ac["hex"].is_string()) {
        new_ac.callsign = new_ac.hex;
      } else {
        new_ac.callsign = "N/A";
      }

      new_ac.baro_alt_ft = ac["alt_baro"];
      if (ac["gs"].is_number()) {
        new_ac.gs = ac["gs"];
      }

      nearest_ac->push_back(new_ac);
    } catch (const std::exception& ex) {
      std::string addr = "unknown ICAO address";
      if (ac["hex"].is_string()) addr = ac["hex"];
      std::cerr << "ERROR from readsb aircraft.json (" << addr
                << "): " << ex.what() << std::endl;
    }
  }

  return SUCCESS;
}
