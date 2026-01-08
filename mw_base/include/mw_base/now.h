#pragma once

#include <cstdint>

namespace mw_base {

// Now(), NowUs() and NowNs() return the current timestamp. They are equivalent
// to their WallClock* counterparts by default, and could be overridden. In
// simulation, for example, they are overridden to return timestamps of the
// simulation clock.
//
// WallClockNow(), WallClockNowUs() and WallClockNowNs() always return the
// current system timestamp, no matter it is in simulation or not.

// Returns the current timestamp in nanoseconds.
int64_t NowNs();

using NowNsImplFunction = int64_t (*)();

// Note: it can only be called while no other threads calling Now*().
void OverrideNowNsImpl(NowNsImplFunction now_ns_impl);

// Returns the current timestamp in microseconds.
inline int64_t NowUs() { return NowNs() / 1000; }

// Returns the current timestamp in milliseconds.
inline int64_t Now() { return NowNs() / 1000000; }

// Returns the current system timestamp in nanoseconds.
int64_t WallClockNowNs();

int64_t SteadyClockNowNs();

// Returns the current system timestamp in microseconds.
inline int64_t WallClockNowUs() { return WallClockNowNs() / 1000; }

// Returns the current system timestamp in milliseconds.
inline int64_t WallClockNow() { return WallClockNowNs() / 1000000; }

int64_t SimTimeNowNs();

}  // namespace mw_base
