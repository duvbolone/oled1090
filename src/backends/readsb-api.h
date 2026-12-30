#ifndef SRC_BACKENDS_READSB_API_H_
#define SRC_BACKENDS_READSB_API_H_
#include "backend.h"

class ReadsbApiBackend : public Backend {
private:
  bool last_req_invalid = false;
  int tries = 0;

public:
  AC_STATUS get_nearest_ac(std::vector<Aircraft> *nearest_ac) override;
};

#endif
