#pragma once
// Force-included for local host fixtures. Never accept a test build where
// assert expressions (including setup and execution) have been compiled out.
#ifdef NDEBUG
#error "HFE regression fixtures require assertions: compile with -UNDEBUG."
#endif
#include <cassert>
