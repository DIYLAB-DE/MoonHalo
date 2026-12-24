// SPDX-License-Identifier: GPL-3.0-or-later

#include "codec.h"

std::optional<bool> Reading::power() const
{
    switch (d7) {
    case 0x0110: case 0x0210: return false;
    case 0x0120: case 0x0220: return true;
    default: return {};
    }
}

int Reading::mode() const
{
    if (!power().has_value()) return -1;
    return (d7 >> 8) == 1 ? 270 : 360;
}

bool Reading::validLevels() const
{
    const int light = d9 & 255;
    const int temp = d9 >> 8;
    return light >= 1 && light <= maxBrightness && temp >= 1 && temp <= maxTemperature;
}

int Reading::brightness() const { return validLevels() ? d9 & 255 : -1; }
int Reading::temperature() const { return validLevels() ? d9 >> 8 : -1; }

int Reading::encode(Control control, int desired) const
{
    if (control == Control::Mode) {
        // A mode command also sets the power byte. Never turn on the light this way.
        if (!power().value_or(false)) return -1;
        if (desired == 270) return 0x0120;
        if (desired == 360) return 0x0220;
        return -1;
    }
    // D9 always writes both levels. Preserve the other byte from a fresh reading.
    if (!validLevels() || desired < 1) return -1;
    if (control == Control::Brightness && desired <= maxBrightness)
        return (d9 & 0xff00) | desired;
    if (control == Control::Temperature && desired <= maxTemperature)
        return (desired << 8) | (d9 & 255);
    return -1;
}
