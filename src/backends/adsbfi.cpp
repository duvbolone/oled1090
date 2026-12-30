#include "adsbfi.h"

#include <cpr/cpr.h>

#include <iostream>
#include <sstream>
#include <vector>

#include "nlohmann/json.hpp"

using json = nlohmann::json;

AC_STATUS AdsbfiBackend::get_nearest_ac(std::vector<Aircraft>* nearest_ac) {
  if (last_req_invalid) {
    tries += 1;
  }

  if (tries >= 3) return BACKEND_DOWN;

  float lat = std::round(ref_lat * 100) / 100;
  float lon = std::round(ref_lon * 100) / 100;
  float dist = std::ceil(threshold_km / 1.852);  // dist has to be in NM.
  // https://opendata.adsb.fi/api/v3/lat/$lat/lon/$lon/dist/$dist
  std::stringstream url;
  url << "https://opendata.adsb.fi/api/v3/lat/";
  url << lat;
  url << "/lon/";
  url << lon;
  url << "/dist/";
  url << dist;
  cpr::Response r = cpr::Get(cpr::Url(url.str()), cpr::Timeout(3000));
  if (r.elapsed > 3) {
    std::cout << "WARNING from adsbfi: timeout (3s) exceeded, waiting and "
                 "trying again, try "
              << tries + 1 << " of 3" << std::endl;
    last_req_invalid = true;
    return BACKEND_DOWN;
  } else if (r.status_code != 200) {
    std::cout << "WARNING from adsbfi: invalid request (status code"
              << r.status_code << "), waiting and trying again, try "
              << tries + 1 << " of 3" << std::endl;
    last_req_invalid = true;
    return BACKEND_DOWN;
  } else {
    if (last_req_invalid)
      std::cout << "adsbfi issue resolved" << std::endl;
    last_req_invalid = false;
    tries = 0;
  }

  json aircraft;
  try {
    aircraft = json::parse(r.text);
  } catch (const std::exception& ex) {
    std::cerr << "ERROR from adsbfi: exception occured: " << ex.what()
              << std::endl;
  }

  if (!aircraft.contains("ac")) {
    std::cerr << "ERROR from adsbfi: invalid json in response" << std::endl;
    return BACKEND_DOWN;
  }

  if (aircraft["ac"].size() == 0) {
    return NO_AIRCRAFT_FOUND;
  }

  json_loop(aircraft["ac"], nearest_ac);

  return SUCCESS;
}
