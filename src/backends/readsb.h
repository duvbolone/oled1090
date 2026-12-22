#ifndef SRC_BACKENDS_READSB_H_
#define SRC_BACKENDS_READSB_H_
#include "aircraft.h"

class ReadsbBackend : public Backend {
 public:
  AC_STATUS get_nearest_ac(std::vector<Aircraft>* nearest_ac) override;
};

#endif
