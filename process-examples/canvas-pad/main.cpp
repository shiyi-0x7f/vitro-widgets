// SPDX-License-Identifier: AGPL-3.0-or-later
#include "canvas.hpp"

#include <algorithm>
#include <sstream>

using namespace vitro_widgets;

// A stateless callback. Coordinates are stored as percentages, so resizing preserves the marker.
Frame render(const View& v)
{
    int x = 50, y = 50, count = 0;
    std::wistringstream input(v.state);
    if (!(input >> x >> y >> count) || x < 0 || x > 100 || y < 0 || y > 100 || count < 0 || count > 999999)
        x = y = 50, count = 0;
    const auto box = [&] { return Box{20 + (v.width - 80) * x / 100., 65 + (v.height - 135) * y / 100., 40, 40}; };
    const Box before = box();
    if (v.event == L"tap" || v.event == L"swipe") {
        x = std::clamp((v.endX - 40) * 100 / (v.width - 80), 0, 100);
        y = std::clamp((v.endY - 85) * 100 / (v.height - 135), 0, 100);
    } else if (v.event == L"key") {
        if (v.key == L"Left" || v.key == L"A") x = std::max(0, x - 10);
        if (v.key == L"Right" || v.key == L"D") x = std::min(100, x + 10);
        if (v.key == L"Up" || v.key == L"W") y = std::max(0, y - 10);
        if (v.key == L"Down" || v.key == L"S") y = std::min(100, y + 10);
        if (v.key == L"Space" || v.key == L"Enter") x = y = 50;
    }
    const bool moved = v.event == L"tap" || v.event == L"swipe" || v.event == L"key";
    if (moved)
        count = (count + 1) % 1000000;
    Frame f;
    f.state = std::to_wstring(x) + L" " + std::to_wstring(y) + L" " + std::to_wstring(count);
    f.durationMs = moved ? 160 : 0;
    const double w = v.width, h = v.height;
    f.rect({6, 0, w - 12, h - 6}, 0x112342, 20);
    f.text({10, 6, w - 20, 42}, L"坐标板   ·   " + std::to_wstring(count), 0xffffff, 20);
    f.rect({16, 54, w - 32, h - 114}, 0x203958, 14);
    f.rect(box(), 0x60e7cf, 14, before);
    f.text({10, h - 56, w - 20, 40}, v.focused ? L"方向键移动   ·   空格居中   ·   Esc 退出" : L"点击或滑动试试", 0xbed4ef, 14);
    return f;
}

int wmain(int argc, wchar_t** argv) { return run(argc, argv, render); }
