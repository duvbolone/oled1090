#include <fstream>
#include "nlohmann/json.hpp"
#include "portable-file-dialogs.h"

#include "earth.h"
#include "aircraft.h"

using json = nlohmann::json;

AC_STATUS get_aircraft(Aircraft* aircraft, double threshold_km, const double ref_lat, const double ref_lon) {
        std::ifstream f("/run/readsb/aircraft.json");
        if (!f.good()) {
                std::cerr << "ERROR: stream is not good." << std::endl;
                aircraft->status = SOURCE_DOWN;
                return SOURCE_DOWN;
        }

	json json_data;
	json all_aircraft;
	try {
		json_data = json::parse(f);
		all_aircraft = json_data["aircraft"];
	}
	catch (const std::exception& ex) {
		//pfd::message("SOURCE error", ex.what(), pfd::choice::ok, pfd::icon::error);
		// This error gets triggered quite frequently due to malformed JSON files, no need to prompt it.
		std::cerr << "ERROR from aircraft.json: " << ex.what() << std::endl;
                aircraft->status = SOURCE_DOWN;
		return SOURCE_DOWN;
	} catch (...) {
		pfd::message("aircraft.json error", "Unknown exception occured, even though it should have been caught. Hmmm.", pfd::choice::ok, pfd::icon::error);
                std::cerr << "ERROR from aircraft.json: Unknown exception occured." << std::endl;
		aircraft->status = SOURCE_DOWN;
		return SOURCE_DOWN;
	}

        f.close();

	std::vector<Aircraft> nearest_ac;
	
	for (json ac : all_aircraft) {
		Aircraft new_ac;

		try {
			if (ac.contains("lat") && ac.contains("lon") && ac.contains("alt_baro")) {
                            if (ac.contains("seen_pos")) {
                                if (ac["seen_pos"] > 15) {
                                    continue;
                                }
                            } else {
                                continue;
                            }

			    double distance = great_circle_distance(static_cast<double>(ac["lat"]), static_cast<double>(ac["lon"]), ref_lat, ref_lon);
			    double altitude_km = (static_cast<double>(ac["alt_baro"])) * 0.0003048;
			    double actual_distance = std::sqrt((distance * distance) + (altitude_km * altitude_km));                          


			    if (actual_distance > threshold_km) {
			        continue;
			    }

    			    new_ac.distance = actual_distance;
			}
			else {
			    continue;
			}

                        if (ac.contains("hex"))
                            new_ac.hex = ac["hex"];

			if (ac.contains("flight")) {
			    new_ac.callsign = ac["flight"];
			}
			else if (ac.contains("hex")) {
			    new_ac.callsign = new_ac.hex;
			}
			else {
			    new_ac.callsign = "N/A";
			}

			new_ac.baro_alt_ft = ac["alt_baro"];
                        if (ac.contains("gs")) {
                            new_ac.gs = ac["gs"];
                        }

			nearest_ac.push_back(new_ac);
		}
		catch (const std::exception& ex) {
                    std::string addr = "unknown ICAO address";
                    if (ac.contains("hex"))
                        addr = ac["hex"];
                    std::cerr << "ERROR from aircraft.json (" << addr << "): " << ex.what() << std::endl;
		}
	}

	if (nearest_ac.size() == 0) {
		aircraft->status = NO_AIRCRAFT_FOUND;
		return NO_AIRCRAFT_FOUND;
	}
	
	int most_close = 0;
	double close_distance = threshold_km + 1;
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
        std::ifstream types_f("***REMOVED***oled1090/aircraft_types.json");
        if (types_f.good()) {
            try {
                json types = json::parse(types_f);
                aircraft->icao_type = types[nearest_ac[most_close].hex];
            } catch (const std::exception& ex) {
                std::cerr << "ERROR when getting aircraft type:" << ex.what() << std::endl;
            }
        }
        types_f.close();
	
	return SUCCESS;
}

