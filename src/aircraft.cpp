#include <cpr/cpr.h>
#include "nlohmann/json.hpp"
#include "portable-file-dialogs.h"

#include "earth.h"
#include "aircraft.h"

using json = nlohmann::json;

AC_STATUS get_aircraft(Aircraft* aircraft, double threshold_km, const double ref_lat, const double ref_lon) {
	cpr::Response ac_data = cpr::Get(cpr::Url("***REMOVED***/data/aircraft.json"), cpr::Timeout(5000));
	if (ac_data.elapsed > 5) {
                std::cerr << "ERROR: tar1090 is unreachable." << std::endl;
		aircraft->status = TAR1090_DOWN;
		return TAR1090_DOWN;
	}
	
	json json_data;
	json all_aircraft;
	try {
		json_data = json::parse(ac_data.text);
		all_aircraft = json_data["aircraft"];
	}
	catch (const std::exception& ex) {
		//pfd::message("TAR1090 error", ex.what(), pfd::choice::ok, pfd::icon::error);
		// This error gets triggered quite frequently due to malformed JSON files, no need to prompt it.
		std::cerr << "ERROR from aircraft.json: " << ex.what() << std::endl;
                aircraft->status = TAR1090_DOWN;
		return TAR1090_DOWN;
	} catch (...) {
		pfd::message("aircraft.json error", "Unknown exception occured, even though it should have been caught. Hmmm.", pfd::choice::ok, pfd::icon::error);
                std::cerr << "ERROR from aircraft.json: Unknown exception occured." << std::endl;
		aircraft->status = TAR1090_DOWN;
		return TAR1090_DOWN;
	}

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

			if (ac.contains("flight")) {
			    new_ac.callsign = ac["flight"];
			}
			// very unlikely that this ever false
			else if (ac.contains("hex")) {
			    new_ac.callsign = ac["hex"];
			}
			else {
			    new_ac.callsign = "N/A";
			}

			new_ac.baro_alt_ft = ac["alt_baro"];

			nearest_ac.push_back(new_ac);
		}
		catch (...) {
			// pfd::message("aircraft.json error", "Unable to fetch some values for an aircraft, skipping...", pfd::choice::ok, pfd::icon::error);
                        // Errors frequently happen here, so just ignore them and continue.
                        
                        std::cerr << "ERROR from aircraft.json: Unable to fetch some values for an aircraft." << std::endl;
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
	
	return SUCCESS;
}

