#pragma once

#include <stddef.h>
#include "Config.h"
#include "InputMapping.h"
#include "InputState.h"
#if ES_JOY_MINI
#include "../controllers/Mocute032/Input.h"
#endif
#if ES_JOY_PS4
#include "../controllers/PS4/Input.h"
#endif
#if ES_JOY_TCQI
#include "../controllers/TCQI/Input.h"
#endif

namespace esjoy {

// One instance per connection. Transport callbacks run outside this class.
class Profiles {
public:
    InputState current;

    void reset() { *this = Profiles{}; }

    // Byte 0 is the HID report ID after removal of the 0xA1 prefix.
    // Neutral and repeated input can be valid. Use differs() to detect changes.
    bool receive(Model hint, const uint8_t* p, size_t n, uint32_t elapsedMs) {
        if (!p || !n) return false;
        if (current.model != Model::AUTO) {
            if (hint != Model::AUTO && hint != current.model) return false;
            hint = current.model;
        }
#if ES_JOY_TCQI
        // Accept keyboard reports only after the BLE transport identifies a TCQI.
        if (hint == Model::TCQI) return tcqi::decodeInput(p, n, current);
#endif
#if ES_JOY_MINI
        if (hint == Model::MINI || (hint == Model::AUTO && mocute032::Input::matches(p, n)))
            return mini_.receive(p, n, elapsedMs, current);
#else
        (void)elapsedMs;
#endif
#if ES_JOY_PS4
        return ps4::decodeInput(hint, p, n, current);
#else
        return false;
#endif
    }

private:
#if ES_JOY_MINI
    mocute032::Input mini_;
#endif
};

} // namespace esjoy
