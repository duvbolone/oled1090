#ifndef SRC_AIRCRAFT_H_
#define SRC_AIRCRAFT_H_

#include <string>
#include <vector>

enum AC_STATUS {
  SUCCESS = 0,
  BACKEND_DOWN = 1,
  NO_AIRCRAFT_FOUND = 2,
  UNKNOWN = 3,
};

struct Aircraft {
  std::string callsign;
  double baro_alt_ft;
  float gs;
  std::string icao_type;
  std::string hex;
  double lat;
  double lon;
  double distance;
  AC_STATUS status = UNKNOWN;
};

AC_STATUS get_aircraft(Aircraft* aircraft, Backend* backend,
                       const std::string ac_types_path);
#endif
