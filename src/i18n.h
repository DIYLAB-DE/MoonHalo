// SPDX-License-Identifier: GPL-3.0-or-later

#pragma once

#include <QCoreApplication>
#include <QLocale>
#include <QTranslator>

class I18n {
    Q_DECLARE_TR_FUNCTIONS(I18n)
public:
    static QLocale locale(const QLocale &system = QLocale::system())
    {
        // Only the primary UI language counts, even when German is a fallback.
        const auto languages = system.uiLanguages();
        const auto primary = languages.isEmpty() ? system.language() : QLocale(languages.first()).language();
        return QLocale(primary == QLocale::German ? QLocale::German : QLocale::English);
    }

    static bool install(QTranslator &translator, const QLocale &locale)
    {
        return locale.language() == QLocale::German
            && translator.load(":/i18n/moonhalo_de.qm")
            && QCoreApplication::installTranslator(&translator);
    }
};
