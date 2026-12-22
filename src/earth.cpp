#include "earth.h"

#include <cmath>

double hav(double x) { return (1 - cos(x)) / 2; }
double archav(double x) { return acos(1 - 2 * x); }

double great_circle_distance(double lat1, double lon1, double lat2,
                             double lon2) {
  lat1 *= DEGREE;
  lat2 *= DEGREE;
  lon1 *= DEGREE;
  lon2 *= DEGREE;

  const double delta_phi = std::fabs(lat2 - lat1);
  const double delta_lambda = std::fabs(lon2 - lon1);
  const double one = hav(delta_phi) + cos(lat1) * cos(lat2) * hav(delta_lambda);
  const double c_angle = archav(one);
  return c_angle * EARTH_RADIUS;
}
