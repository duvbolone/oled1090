#ifndef __ADSBFI_H__
#define __ADSBFI_H__
#include "aircraft.h"

class AdsbfiBackend : public Backend {
private:
    bool last_req_invalid = false;
    int tries = 0;
public:
    AC_STATUS get_nearest_ac(std::vector<Aircraft>* nearest_ac) override;
};

#endif
