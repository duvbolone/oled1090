#ifndef SRC_BACKEND_H_
#define SRC_BACKEND_H_

#include <string>
#include <vector>

#include "nlohmann/json.hpp"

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

class Backend {
 protected:
  void json_loop(nlohmann::json& aircraft,
                 std::vector<Aircraft>* nearest_aircraft);

 public:
  std::string name = "";
  std::string path = "";
  double ref_lat = 0;
  double ref_lon = 0;
  double threshold_km = 10;
  bool should_limit = false;
  bool provides_types = false;

  virtual AC_STATUS get_nearest_ac(std::vector<Aircraft>* nearest_ac) = 0;

  virtual ~Backend() = default;
};

AC_STATUS get_aircraft(Aircraft* aircraft, Aircraft* previous_aircraft, Backend* backend,
                       const std::string ac_types_path);

#endif