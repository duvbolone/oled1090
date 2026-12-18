#ifndef __READSB_H__
#define __READSB_H__
#include "aircraft.h"

class ReadsbBackend : public Backend {
public:
    AC_STATUS get_nearest_ac(std::vector<Aircraft>* nearest_ac) override;
};

#endif