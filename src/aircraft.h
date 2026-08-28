#ifndef __AIRCRAFT_H__
#define __AIRCRAFT_H__
enum AC_STATUS {
	SUCCESS = 0,
	SOURCE_DOWN = 1,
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

AC_STATUS get_aircraft(Aircraft* aircraft, double threshold_km, const double ref_lat, const double ref_lon);
#endif
