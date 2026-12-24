// SPDX-License-Identifier: GPL-3.0-or-later

#pragma once

#include <optional>

enum class Control { Brightness, Temperature, Mode };

struct Reading {
    // Measured on the RD280U. Higher temperature levels mean cooler light.
    static constexpr int maxBrightness = 10;
    static constexpr int maxTemperature = 7;

    int d7 = -1, d9 = -1;
    std::optional<bool> power() const;
    int mode() const;
    int brightness() const;
    int temperature() const;
    int encode(Control control, int desired) const;

private:
    bool validLevels() const;
};
