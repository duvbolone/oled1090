#include "backend.h"

#include <fstream>
#include <iostream>

#include "earth.h"
#include "nlohmann/json.hpp"

using json = nlohmann::json;

std::ifstream types_f;

void Backend::json_loop(json &aircraft,
                        std::vector<Aircraft> *nearest_aircraft) {
  for (json ac : aircraft) {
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
        new_ac.baro_alt_ft = ac["alt_baro"];
      } else {
        continue;
      }

      if (ac["hex"].is_string())
        new_ac.hex = ac["hex"];

      if (ac["flight"].is_string()) {
        new_ac.callsign = ac["flight"];
      } else if (ac["hex"].is_string()) {
        new_ac.callsign = new_ac.hex;
      } else {
        new_ac.callsign = "N/A";
      }

      if (provides_types) {
        if (ac["t"].is_string()) {
          new_ac.icao_type = ac["t"];
        }
      }

      if (ac["gs"].is_number()) {
        new_ac.gs = ac["gs"];
      }

      nearest_aircraft->push_back(new_ac);
    } catch (const std::exception &ex) {
      std::string addr = "unknown ICAO address";
      if (ac["hex"].is_string())
        addr = ac["hex"];
      std::cerr << "ERROR from " << this->name << " (" << addr
                << "): " << ex.what() << std::endl;
    }
  }
}

AC_STATUS get_aircraft(Aircraft *aircraft, Aircraft *previous_aircraft,
                       Backend *backend, const std::string ac_types_path) {
  std::vector<Aircraft> nearest_ac;

  AC_STATUS status = backend->get_nearest_ac(&nearest_ac);
  if (status != SUCCESS) {
    aircraft->status = status;
    return status;
  }
  if (nearest_ac.size() == 0) {
    aircraft->status = NO_AIRCRAFT_FOUND;
    return NO_AIRCRAFT_FOUND;
  }

  if (nearest_ac.size() > 1) {
    int most_close = 0;
    double close_distance = backend->threshold_km + 1;
    int i = 0;
    for (Aircraft ac : nearest_ac) {
      if (ac.distance < close_distance) {
        most_close = i;
        close_distance = ac.distance;
      }

      i++;
    }
    *aircraft = nearest_ac[most_close];
  } else {
    *aircraft = nearest_ac[0];
  }
  aircraft->status = SUCCESS;
  if (aircraft->icao_type.empty()) {
    if (aircraft->hex != previous_aircraft->hex) {
      if (!types_f.is_open()) {
        types_f.open(ac_types_path);
      }
      if (types_f.good()) {
        try {
          json types = json::parse(types_f);
          aircraft->icao_type = types[aircraft->hex];
        } catch (const std::exception &ex) {
          std::cerr << "ERROR when getting aircraft type for " << aircraft->hex
                    << ": " << ex.what() << std::endl;
        }
        types_f.close();
      } else {
        types_f.close();
      }
    } else {
      aircraft->icao_type = previous_aircraft->icao_type;
    }
  }

  *previous_aircraft = *aircraft;

  return SUCCESS;
}