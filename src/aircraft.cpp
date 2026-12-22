#include "aircraft.h"

#include <fstream>
#include <iostream>

#include "nlohmann/json.hpp"

using json = nlohmann::json;

AC_STATUS get_aircraft(Aircraft* aircraft, Backend* backend,
                       const std::string ac_types_path) {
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
  aircraft->status = SUCCESS;
  std::ifstream types_f(ac_types_path);
  if (types_f.good()) {
    try {
      json types = json::parse(types_f);
      aircraft->icao_type = types[nearest_ac[most_close].hex];
    } catch (const std::exception& ex) {
      std::cerr << "ERROR when getting aircraft type:" << ex.what()
                << std::endl;
    }
  }
  types_f.close();

  return SUCCESS;
}