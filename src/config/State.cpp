#include "config/State.h"

namespace nexys {

AppState& State() {
    static AppState state;
    return state;
}

} // namespace nexys
