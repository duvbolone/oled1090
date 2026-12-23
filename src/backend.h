#ifndef SRC_BACKEND_H_
#define SRC_BACKEND_H_

#include <string>
#include <vector>

#include "aircraft.h"

class Backend {
 protected:
  void json_loop(const std::vector<Aircraft>& aircraft, nearest_aircraft);

 public:
  std::string path = "";
  double ref_lat = 0;
  double ref_lon = 0;
  double threshold_km = 10;
  bool should_limit = false;

  virtual AC_STATUS get_nearest_ac(std::vector<Aircraft>* nearest_ac) = 0;

  virtual ~Backend() = default;
};

#endif