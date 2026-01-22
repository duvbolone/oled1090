#ifndef __EARTH_H__
#define __EARTH_H__

#include <cmath>

const double DEGREE       = 3.141592653589793 / 180;
const double EARTH_RADIUS = 6378.137; // km

double great_circle_distance(double lat1, double lon1, double lat2, double lon2);
#endif
