// SPDX-License-Identifier: GPL-3.0-or-later

#include "i18n.h"
#include "ddc.h"
#include <QRegularExpression>

QStringList Device::target() const
{
    QStringList args{"--mfg", "BNQ", "--model", "BenQ RD280U"};
    if (!serial.isEmpty()) return args << "--sn" << serial;
    if (bus >= 0) return args << "--bus" << QString::number(bus);
    return {};
}

Detection detect(const QString &text)
{
    // The display number only marks the start of a block. Never use it as a target.
    static const QRegularExpression header(R"(^Display\s+\d+$)");
    static const QRegularExpression busLine(R"(^I2C bus:\s*/dev/i2c-(\d+)$)");
    static const QRegularExpression model(R"(^Monitor:\s*BNQ:BenQ RD280U(?::(.*))?$)");
    static const QRegularExpression placeholder(R"(^(?:0+|-+|unknown|none|nil|\(null\)|n/a)$)",
                                                QRegularExpression::CaseInsensitiveOption);
    std::optional<Device> selected;
    Device device;
    bool valid = false;
    for (QString line : text.split('\n')) {
        line = line.trimmed();
        if (line.startsWith("Display ") || line.startsWith("Invalid display") || line.isEmpty()) {
            valid = header.match(line).hasMatch();
            device = {};
        } else if (valid) {
            const auto bus = busLine.match(line);
            if (bus.hasMatch()) device.bus = bus.captured(1).toInt();
            if (line.startsWith("DRM connector:") || line.startsWith("DRM_connector:"))
                device.connector = line.section(':', 1).trimmed();
            const auto match = model.match(line);
            if (match.hasMatch()) {
                device.serial = match.captured(1).trimmed();
                if (placeholder.match(device.serial).hasMatch()) device.serial.clear();
                if (selected)
                    return {{}, I18n::tr("Multiple RD280U monitors connected. Connect just one to control the light.")};
                selected = device;
            }
        }
    }
    if (!selected || selected->target().isEmpty())
        return {{}, I18n::tr("No BenQ RD280U detected. Check the connection and DDC/CI.")};
    return {selected, {}};
}

QString nameOf(Register reg) { return reg == Register::D7 ? "D7" : "D9"; }

QString hexValue(int value, int width)
{
    return "0x" + QString("%1").arg(value, width, 16, QChar('0')).toUpper();
}

int rawValue(Register reg, const QString &text)
{
    // Terse D7 output omits SH. MH and ML describe the maximum.
    static const QRegularExpression pattern(
        R"(^Raw value:\s*opcode=0x(d[79]),\s*mh=0x[0-9a-f]{2},\s*ml=0x[0-9a-f]{2},\s*sh=0x([0-9a-f]{2}),\s*sl=0x([0-9a-f]{2})(?:,|\s|$))",
        QRegularExpression::CaseInsensitiveOption | QRegularExpression::MultilineOption);
    const auto m = pattern.match(text);
    if (!m.hasMatch() || m.captured(1).toUpper() != nameOf(reg)) return -1;
    return (m.captured(2).toInt(nullptr, 16) << 8) | m.captured(3).toInt(nullptr, 16);
}

QStringList getArgs(const Device &device, Register reg)
{
    auto args = device.target();
    if (args.isEmpty()) return {};
    return args << "--verbose" << "getvcp" << nameOf(reg);
}

QStringList setArgs(const Device &device, Register reg, int value)
{
    auto args = device.target();
    if (args.isEmpty() || value < 0 || value > 65535) return {};
    return args << "--permit-unknown-feature" << "--noverify" << "setvcp" << nameOf(reg)
                << hexValue(value, value > 255 ? 4 : 2);
}
