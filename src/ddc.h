// SPDX-License-Identifier: GPL-3.0-or-later

#pragma once

#include <QStringList>
#include <optional>

struct Device {
    QString serial;
    int bus = -1;
    QString connector;
    bool operator==(const Device &) const = default;
    QStringList target() const;
};

struct Detection {
    std::optional<Device> selected;
    QString problem;
};

Detection detect(const QString &text);

enum class Register { D7, D9 };
QString nameOf(Register reg);
QString hexValue(int value, int width);
int rawValue(Register reg, const QString &text);
QStringList getArgs(const Device &device, Register reg);
QStringList setArgs(const Device &device, Register reg, int value);
