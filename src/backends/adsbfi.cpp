#include <fstream>
#include <sstream>
#include <cpr/cpr.h>
#include "nlohmann/json.hpp"
#include "portable-file-dialogs.h"

#include "earth.h"
#include "adsbfi.h"

using json = nlohmann::json;

AC_STATUS AdsbfiBackend::get_nearest_ac(std::vector<Aircraft>* nearest_ac) {
    if (last_req_invalid) {
        tries += 1;
    }

    if (tries >= 3)
        return BACKEND_DOWN;

    float lat = std::round(ref_lat*100)/100;
    float lon = std::round(ref_lon*100)/100;
    float dist = std::ceil(threshold_km / 1.852); // dist has to be in NM.
    // https://opendata.adsb.fi/api/v3/lat/$lat/lon/$lon/dist/$dist
    std::stringstream url;
    url << "https://opendata.adsb.fi/api/v3/lat/";
    url << lat;
    url << "/lon/";
    url << lon;
    url << "/dist/";
    url << dist;
    cpr::Response r = cpr::Get(cpr::Url(url.str()), cpr::Timeout(3000));
    if (r.status_code != 200) {
        std::cout << "WARNING from adsbfi: invalid request (status code" << r.status_code << "), waiting and trying again, try" << tries << " of 3" << std::endl;
        last_req_invalid = true;
        return BACKEND_DOWN;
    } else if (r.elapsed > 3) {
        std::cout << "WARNING from adsbfi: timeout (3s) exceeded" << std::endl;
        return BACKEND_DOWN;
    } else {
        last_req_invalid = false;
        tries = 0;
    }

    json aircraft;
    try {
        aircraft = json::parse(r.text);
    } catch (const std::exception &ex) {
        std::cerr << "ERROR from adsbfi: exception occured: " << ex.what() << std::endl;
    }

    if (!aircraft.contains("ac")) {
        std::cerr << "ERROR from adsbfi: invalid json in response" << std::endl;
        return BACKEND_DOWN;
    }

    for (json ac : aircraft["ac"]) {
    	Aircraft new_ac;
    	try {
    		if (ac["lat"].is_number() && ac["lon"].is_number() && ac["alt_baro"].is_number()) {
    			if (ac["seen_pos"].is_number()) {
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
    
    		if (ac["hex"].is_string())
    		    new_ac.hex = ac["hex"];
    
    		if (ac["flight"].is_string()) {
    		    new_ac.callsign = ac["flight"];
    		}
    		else if (ac["hex"].is_string()) {
    		    new_ac.callsign = new_ac.hex;
    		}
    		else {
    		    new_ac.callsign = "N/A";
    		}
    
    		new_ac.baro_alt_ft = ac["alt_baro"];
    		if (ac["gs"].is_number()) {
    			new_ac.gs = ac["gs"];
    		}
    
    		nearest_ac->push_back(new_ac);
    	}
    	catch (const std::exception& ex) {
    		std::string addr = "unknown ICAO address";
    		if (ac["hex"].is_string())
    			addr = ac["hex"];
    		std::cerr << "ERROR from adsbfi (" << addr << "): " << ex.what() << std::endl;
    	}
    }

    return SUCCESS;
}
