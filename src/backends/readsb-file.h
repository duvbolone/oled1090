#ifndef SRC_BACKENDS_READSB_FILE_H_
#define SRC_BACKENDS_READSB_FILE_H_
#include "backend.h"

class ReadsbFileBackend : public Backend {
 public:
  AC_STATUS get_nearest_ac(std::vector<Aircraft>* nearest_ac) override;
};

#endif
