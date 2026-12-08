#undef NDEBUG
#include <cassert>
#include <cstdint>
#include <cstdio>
#include <initializer_list>

#include "../../include/FrontBackConfirmChord.h"

using freeink::input_detail::ADC_LADDER_RELEASED;
using freeink::input_detail::ADC_LADDER_UNCLEAN;
using Chord = freeink::input_detail::FrontBackConfirmChord;

void frame(Chord& chord, uint32_t now, bool level, bool released = false) {
  chord.beginFrame();
  chord.sample(level, released, now);
}

int main() {
  assert(Chord::matches(1966, ADC_LADDER_UNCLEAN, 2000));
  assert(Chord::matches(Chord::MIN_MV, ADC_LADDER_UNCLEAN, 2000));
  assert(Chord::matches(Chord::MAX_MV, ADC_LADDER_UNCLEAN, 2000));
  assert(!Chord::matches(Chord::MIN_MV - 1, ADC_LADDER_UNCLEAN, 2000));
  assert(!Chord::matches(Chord::MAX_MV + 1, ADC_LADDER_UNCLEAN, 2000));
  assert(!Chord::matches(1966, ADC_LADDER_RELEASED, 4095));
  assert(!Chord::matches(1966, 1, 2000));  // Never take over a clean key's window.
  for (int mv : {33, 1004, 1113, 1185, 2200, 2800, 3300}) {
    assert(!Chord::matches(mv, ADC_LADDER_UNCLEAN, 2000));
  }

  // A single averaged edge in the chord band neither blocks nor fires.
  Chord edge;
  frame(edge, 0, true);
  assert(!edge.blocksInput() && !edge.wasTriggered());
  frame(edge, 8, false);
  assert(!edge.blocksInput() && !edge.wasTriggered());
  frame(edge, 1000, false, true);
  assert(!edge.blocksInput() && !edge.wasTriggered());
  for (uint32_t now = 2000; now < 2000 + Chord::QUALIFY_MS; now += 8) {
    frame(edge, now, true);
    assert(!edge.blocksInput() && !edge.wasTriggered());
  }
  frame(edge, 2000 + Chord::QUALIFY_MS, false, true);
  assert(!edge.blocksInput() && !edge.wasTriggered());

  Chord held;
  frame(held, 100, true);
  frame(held, 100 + Chord::QUALIFY_MS, true);
  assert(held.blocksInput() && !held.wasTriggered());
  frame(held, 100 + Chord::HOLD_MS - 1, true);
  assert(!held.wasTriggered());
  frame(held, 100 + Chord::HOLD_MS, true);
  assert(held.blocksInput() && !held.wasTriggered());
  // Releasing either key alone is insufficient; release both before sleeping.
  frame(held, 1200, false);
  assert(held.blocksInput() && !held.wasTriggered());
  frame(held, 1400, false, true);
  assert(held.blocksInput() && held.wasTriggered());
  frame(held, 1408, false, true);
  assert(!held.blocksInput() && !held.wasTriggered());

  Chord shortHold;
  frame(shortHold, 0, true);
  frame(shortHold, Chord::QUALIFY_MS, true);
  frame(shortHold, Chord::HOLD_MS - 1, false);
  assert(shortHold.blocksInput() && !shortHold.wasTriggered());
  // Returning to the band without full release cannot re-arm an aborted chord.
  frame(shortHold, 2000, true);
  assert(shortHold.blocksInput() && !shortHold.wasTriggered());
  frame(shortHold, 2008, false, true);
  frame(shortHold, 2016, false, true);
  assert(!shortHold.blocksInput() && !shortHold.wasTriggered());
  frame(shortHold, 3000, true);
  frame(shortHold, 3000 + Chord::QUALIFY_MS, true);
  frame(shortHold, 4000, true);
  frame(shortHold, 4008, false, true);
  assert(shortHold.wasTriggered());

  Chord wrapped;
  const uint32_t start = UINT32_MAX - 300;
  frame(wrapped, start, true);
  frame(wrapped, start + Chord::QUALIFY_MS, true);
  frame(wrapped, start + Chord::HOLD_MS, true);
  frame(wrapped, start + Chord::HOLD_MS + 8, false, true);
  assert(wrapped.wasTriggered());
  wrapped.reset();
  assert(!wrapped.blocksInput() && !wrapped.wasTriggered());
  std::puts("Front Back+Confirm chord: qualification, hold, release, cancellation and wrap passed");
}
