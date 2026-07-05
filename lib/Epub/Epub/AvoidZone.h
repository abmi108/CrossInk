#pragma once
#include <cstdint>

// Dead-pixel corner avoidance for the reader.
//
// A hardware dead-pixel patch sits at a fixed *physical* corner of the panel.
// The reader can reflow the few text lines nearest that corner so their text
// wraps inward and skips the damaged pixels. Because the panel rotates, the
// physical corner maps to different logical corners of the content area; the
// resolved geometry below is expressed in oriented content coordinates that the
// layout engine already works in (x grows right, y grows down from the top of
// the reading area).

// Raw, app-provided configuration. Threaded from CrossPointSettings into the
// layout pipeline the same way other layout flags are, so lib/Epub stays
// decoupled from the app settings singleton.
struct AvoidZoneParams {
  uint8_t lines = 0;      // affected text lines nearest the patch; 0 disables the feature
  uint8_t insetPct = 0;   // horizontal reflow inset, as a percent of reading width
};

// Resolved geometry for the current orientation. Computed once per layout from
// AvoidZoneParams + orientation + reading width (see Section::resolveAvoidZone).
struct AvoidZone {
  bool active = false;
  bool bandAtBottom = false;  // false: band hugs the top of each page; true: the bottom
  bool insetOnRight = true;   // false: reflow/shift lines in from the left; true: shorten on the right
  uint8_t lines = 0;          // band height, in text lines
  uint16_t insetPx = 0;       // horizontal inset, in pixels

  // Compact fingerprint of everything that changes the laid-out result. Folded
  // into the section cache key so toggling/tuning the feature (or rotating into
  // a different corner) invalidates stale cached layouts.
  uint32_t cacheKey() const {
    if (!active) {
      return 0;
    }
    return (static_cast<uint32_t>(lines) << 24) | (static_cast<uint32_t>(insetPx & 0x3FFF) << 2) |
           (bandAtBottom ? 0x2u : 0u) | (insetOnRight ? 0x1u : 0u) | 0x40000000u /* active marker */;
  }
};
