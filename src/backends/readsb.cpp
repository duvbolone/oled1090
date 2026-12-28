#include "readsb.h"

#include <fstream>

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

  if (all_aircraft.size() == 0) {
    return NO_AIRCRAFT_FOUND;
  }

  json_loop(all_aircraft, nearest_ac);

  return SUCCESS;
}
