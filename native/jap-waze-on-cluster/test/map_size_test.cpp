// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright (C) 2026 Robert Nisipeanu
/* Host test of the map's size (map_size.h): what parses, the rect each size
 * takes on the 1920x720 panel, the app's choice kept across a restart and
 * replacing the configuration's, bad values counting as 100, a choice that
 * does not parse refused, the shipped conf at 100. */
#include <unistd.h>

#include <cstdio>
#include <fstream>
#include <string>

#include "map_size.h"

using namespace woc;

static int failures;

static void ok(const char *name, bool cond)
{
    std::printf("%-4s %s\n", cond ? "ok" : "FAIL", name);
    if (!cond) failures++;
}

static bool rect_is(const MapRect &r, uint32_t x, uint32_t y, uint32_t w, uint32_t h)
{
    return r.x == x && r.y == y && r.w == w && r.h == h;
}

int main()
{
    unsigned p = 0;
    ok("100 to 150 parse", parse_map_size("100", &p) && p == 100 && parse_map_size("150", &p) && p == 150);
    ok("between the steps: rounded down", parse_map_size("127", &p) && p == 120);
    p = 7;
    ok("out of range or not a number: refused, untouched",
       !parse_map_size("90", &p) && !parse_map_size("160", &p) && !parse_map_size("", &p) &&
           !parse_map_size("1e2", &p) && !parse_map_size("-120", &p) && !parse_map_size(" 120", &p) &&
           !parse_map_size("0120", &p) && p == 7);

    ok("100: no rect (the map slot)", !map_size_rect(100, 1920, 720).set());
    ok("110: 1196x528 centred", rect_is(map_size_rect(110, 1920, 720), 362, 96, 1196, 528));
    ok("120: 1304x576 centred", rect_is(map_size_rect(120, 1920, 720), 308, 72, 1304, 576));
    ok("150: the panel's full height", rect_is(map_size_rect(150, 1920, 720), 144, 0, 1632, 720));
    const MapRect small = map_size_rect(150, 1200, 720);
    ok("a narrow target: fitted, shape kept", small.w == 1200 && small.h == 528 && small.x == 0 && small.y == 96);
    for (unsigned s = 110; s <= 150; s += 10) {
        const MapRect r = map_size_rect(s, 1920, 720);
        if (r.w % 2 || r.h % 2 || !r.fits(1920, 720))
            ok("every size: even sides inside the panel", false);
    }

    const std::string path = "/tmp/woc-size-test-" + std::to_string(getpid()) + ".conf";
    unlink(path.c_str());
    ok("default: 100", MapSizeSetting("100", path).pct() == 100 && MapSizeSetting("", path).pct() == 100);
    ok("the configuration's 120", MapSizeSetting("120", path).pct() == 120);
    ok("the configuration's bad value: 100", MapSizeSetting("big", path).pct() == 100);
    {
        MapSizeSetting m("100", path);
        ok("the app's 140", m.set("140") && m.pct() == 140);
        ok("a choice that does not parse: refused, nothing changed", !m.set("200") && !m.set("") && m.pct() == 140);
    }
    ok("the app's choice kept across a restart, over the configuration's", MapSizeSetting("110", path).pct() == 140);
    {
        std::ofstream f(path);
        f << "map_size = huge\n";
    }
    ok("a bad value in the file: 100", MapSizeSetting("120", path).pct() == 100);
    {
        std::ofstream f(path);
        f << "other = 1\n";
    }
    ok("a file without the setting: the configuration's", MapSizeSetting("120", path).pct() == 120);
    unlink(path.c_str());
    {
        MapSizeSetting m("100", "/nonexistent-dir/size.conf");
        ok("a file that cannot be written: the choice still in effect", m.set("130") && m.pct() == 130);
    }

    std::ifstream conf("jap-waze-on-cluster.conf");
    std::string line, shipped;
    while (std::getline(conf, line))
        if (line.compare(0, 11, "map_size = ") == 0)
            shipped = line.substr(11);
    ok("the shipped conf: 100", shipped == "100");

    std::printf("%s\n", failures ? "FAILED" : "all ok");
    return failures ? 1 : 0;
}
