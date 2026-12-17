// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright (C) 2026 Robert Nisipeanu
#include "map_size.h"

#include <fcntl.h>
#include <unistd.h>

#include <cstdio>
#include <fstream>

#include "log.h"
#include "map_geometry.h"

namespace woc {

namespace {

const char kKey[] = "map_size";

/* The size from `value`, or 100 with a warning naming where it came from. */
unsigned parse_or_default(const std::string &value, const std::string &from)
{
    unsigned pct;
    if (parse_map_size(value, &pct))
        return pct;
    log_warn("%s: %s must be a whole number from %u to %u, not \"%s\": the map stays at %u", from.c_str(), kKey,
             kMapSizeMin, kMapSizeMax, value.c_str(), kMapSizeMin);
    return kMapSizeMin;
}

}  // namespace

bool parse_map_size(const std::string &text, unsigned *pct)
{
    if (text.empty() || text.size() > 3)
        return false;
    unsigned n = 0;
    for (char c : text) {
        if (c < '0' || c > '9')
            return false;
        n = n * 10 + (unsigned)(c - '0');
    }
    if (n < kMapSizeMin || n > kMapSizeMax)
        return false;
    *pct = n - (n - kMapSizeMin) % kMapSizeStep;
    return true;
}

MapRect map_size_rect(unsigned pct, uint32_t tw, uint32_t th)
{
    MapRect r;
    if (pct <= kMapSizeMin || tw < 16 || th < 16)
        return r;
    uint64_t w = (uint64_t)crk::kMapAreaWidth * pct / 100, h = (uint64_t)crk::kMapAreaHeight * pct / 100;
    if (w > tw) {   /* shape kept: shrink both to the narrower fit */
        h = h * tw / w;
        w = tw;
    }
    if (h > th) {
        w = w * th / h;
        h = th;
    }
    r.w = (uint32_t)w & ~1u;
    r.h = (uint32_t)h & ~1u;
    r.x = (tw - r.w) / 2;
    r.y = (th - r.h) / 2;
    return r;
}

MapSizeSetting::MapSizeSetting(const std::string &conf, const std::string &path) : path_(path)
{
    pct_ = conf.empty() ? kMapSizeMin : parse_or_default(conf, "settings");
    if (path_.empty() || access(path_.c_str(), F_OK) != 0)
        return;
    std::ifstream f(path_);
    if (!f) {
        log_warn("%s: cannot read it: the map stays at %u", path_.c_str(), pct_);
        return;
    }
    std::string line, value;
    const std::string prefix = std::string(kKey) + " = ";
    bool found = false;
    while (std::getline(f, line))
        if (line.compare(0, prefix.size(), prefix) == 0) {
            value = line.substr(prefix.size());
            found = true;
        }
    if (found)
        pct_ = parse_or_default(value, path_);
}

bool MapSizeSetting::set(const std::string &value)
{
    unsigned pct;
    if (!parse_map_size(value, &pct))
        return false;
    pct_ = pct;
    if (path_.empty())
        return true;
    const std::string text = std::string(kKey) + " = " + std::to_string(pct) + "\n", tmp = path_ + ".tmp";
    const int fd = open(tmp.c_str(), O_WRONLY | O_CREAT | O_TRUNC | O_CLOEXEC, 0644);
    const bool whole = fd >= 0 && write(fd, text.data(), text.size()) == (ssize_t)text.size() && fsync(fd) == 0;
    if (fd >= 0)
        close(fd);
    if (!whole || rename(tmp.c_str(), path_.c_str()) != 0) {
        unlink(tmp.c_str());
        log_warn("map size: cannot write %s; the map stays at %u%% until the service stops", path_.c_str(), pct_);
    }
    return true;
}

}  // namespace woc
