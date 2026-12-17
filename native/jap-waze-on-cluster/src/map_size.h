// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright (C) 2026 Robert Nisipeanu
/* The map's size on the cluster, in percent of the map area (map_geometry.h,
 * the stock map's 1088x480 between the dials): 100 to 150 in steps of 10.
 * 100 is the map slot, as before. Above 100 the map leaves the slot (which
 * cannot hold more than its own 1088x480) and goes on the whole-panel target
 * `panel`, the map area grown by the size with its shape kept, centred,
 * over the inner edges of the dials; 150 is the cluster's full height.
 *
 * map_size in the configuration, unless the app's choice is saved in
 * map_size_file, which the app's buttons write ({"cmd":"map-size",
 * "pct":"N"} on the control socket). A value that is not a whole number from
 * 100 to 150 counts as 100, with a warning; one between the steps is rounded
 * down to a step. The file is written whole and renamed into place; one that
 * cannot be written leaves the choice in effect until the service stops,
 * with a warning. */
#ifndef WOC_MAP_SIZE_H
#define WOC_MAP_SIZE_H

#include <stdint.h>

#include <string>

#include "map_rect.h"

namespace woc {

const unsigned kMapSizeMin = 100, kMapSizeMax = 150, kMapSizeStep = 10;

/* "N" with N a whole number from 100 to 150 into *pct, rounded down to a
 * step; false for anything else, *pct untouched. */
bool parse_map_size(const std::string &text, unsigned *pct);

/* Where a map of size pct goes in a tw x th whole-panel target: the map
 * area times pct/100, both sides even, no larger than the target (the
 * shape kept), centred. Unset (w 0) for 100 or less. */
MapRect map_size_rect(unsigned pct, uint32_t tw, uint32_t th);

class MapSizeSetting {
public:
    /* conf: map_size's value; path: the app's choice. */
    MapSizeSetting(const std::string &conf, const std::string &path);
    unsigned pct() const { return pct_; }
    /* The app's choice, "100" to "150"; false for any other value, nothing
     * changed. */
    bool set(const std::string &value);

private:
    std::string path_;
    unsigned pct_ = kMapSizeMin;
};

}  // namespace woc

#endif
