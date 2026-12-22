#ifndef SRC_EARTH_H_
#define SRC_EARTH_H_

const double DEGREE = 3.141592653589793 / 180;
const double EARTH_RADIUS = 6378.137;  // km

double great_circle_distance(double lat1, double lon1, double lat2,
                             double lon2);
#endif
