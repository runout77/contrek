/*
 * VerticalPolygonFinder.cpp
 *
 * Copyright (c) 2025-2026 Emanuele Cesaroni
 *
 * Licensed under the GNU Affero General Public License v3 (AGPLv3).
 * See the LICENSE file in this directory for the full license text.
 */

#pragma once
#include "PolygonFinder.h"

class VerticalPolygonFinder : public PolygonFinder {
 public:
  VerticalPolygonFinder(Bitmap* bitmap,
                        Matcher* matcher,
                        Bitmap* test_bitmap,
                        const Options& options)
      : PolygonFinder(bitmap, matcher, test_bitmap, options, 0, -1, true) {
  }
};
