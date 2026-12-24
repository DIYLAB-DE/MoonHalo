// SPDX-License-Identifier: GPL-3.0-or-later

#pragma once

#include <QIcon>
#include <QPainter>
#include <QPushButton>

// Keep icons legible when the icon theme differs from the desktop palette.
inline void symbol(QPushButton *button, const QString &name)
{
    const auto source = QIcon::fromTheme(name);
    if (source.isNull()) return;
    QIcon result;
    for (int size : {16, 22, 32, 48, 64}) {
        auto image = source.pixmap(size);
        QPainter p(&image);
        p.setCompositionMode(QPainter::CompositionMode_SourceIn);
        p.fillRect(image.rect(), button->palette().color(QPalette::Active, QPalette::ButtonText));
        p.end();
        result.addPixmap(image);
    }
    button->setIcon(result);
}
