// SPDX-License-Identifier: GPL-3.0-or-later

#include "i18n.h"
#include "panel.h"
#include <KDBusService>
#include <KStatusNotifierItem>
#include <QApplication>
#include <QCommandLineParser>
#include <QDBusConnection>
#include <QLibraryInfo>
#include <QMenu>
#include <QScreen>
#include <QTranslator>

class Application : public QApplication {
    Q_OBJECT
public:
    using QApplication::QApplication;
signals:
    void colorsChanged();
protected:
    bool event(QEvent *e) override
    {
        const bool ok = QApplication::event(e);
        if (e->type() == QEvent::ApplicationPaletteChange) emit colorsChanged();
        return ok;
    }
};

int main(int argc, char **argv)
{
    Application app(argc, argv);
    app.setApplicationName("moonhalo");
    app.setApplicationDisplayName("MoonHalo");
    app.setOrganizationDomain("diylab.de");
    app.setOrganizationName("diylab");
    app.setDesktopFileName("de.diylab.moonhalo");
    app.setApplicationVersion(MOONHALO_VERSION);
    app.setQuitOnLastWindowClosed(false);
    app.setWindowIcon(QIcon(":/de.diylab.moonhalo.svg"));
    const auto locale = I18n::locale();
    QTranslator translations, translator;
    I18n::install(translations, locale);
    if (locale.language() == QLocale::German
        && translator.load(locale, "qtbase", "_", QLibraryInfo::path(QLibraryInfo::TranslationsPath)))
        app.installTranslator(&translator);

    QCommandLineParser parser;
    parser.setApplicationDescription(I18n::tr("Control the rear MoonHalo light on a BenQ RD280U from the KDE Plasma system tray."));
    parser.addHelpOption();
    parser.addVersionOption();
    parser.addOption({"on", I18n::tr("Turn the light on.")});
    parser.addOption({"off", I18n::tr("Turn the light off.")});
    parser.addOption({"show", I18n::tr("Show the controls.")});
    parser.process(app);
    if (parser.optionNames().size() > 1 || !parser.positionalArguments().isEmpty()) parser.showHelp(2);
    KDBusService instance(KDBusService::Unique);
    if (!instance.isRegistered()) return 1;

    Process ddc;
    Controller controller(ddc);
    Panel panel(controller);
    KStatusNotifierItem tray("moonhalo");
    tray.setCategory(KStatusNotifierItem::Hardware);
    tray.setTitle("MoonHalo");
    tray.setStatus(KStatusNotifierItem::Active);
    tray.setStandardActionsEnabled(false);
    auto menu = new QMenu;
    auto on = menu->addAction(I18n::tr("Turn on"), [&]{ controller.power(true); });
    auto off = menu->addAction(I18n::tr("Turn off"), [&]{ controller.power(false); });
    menu->addSeparator();
    menu->addAction(QIcon::fromTheme("application-exit"), I18n::tr("Quit"), &app, &QCoreApplication::quit);
    tray.setContextMenu(menu);
    QObject::connect(&tray, &KStatusNotifierItem::activateRequested, &panel, &Panel::present);
    auto colors = [&] {
        const auto icon = ringIcon(app.palette().color(QPalette::WindowText));
        tray.setIconByPixmap(icon);
        tray.setToolTipIconByPixmap(icon);
    };
    QObject::connect(&app, &Application::colorsChanged, &tray, colors);
    colors();
    tray.setToolTipTitle("MoonHalo");
    auto sync = [&] {
        const bool found = controller.connected();
        on->setEnabled(found);
        off->setEnabled(found);
        QString info = found ? "BenQ RD280U · " + controller.status() : controller.status();
        if (!controller.error.isEmpty()) info += "\n" + controller.error;
        tray.setToolTipSubTitle(info);
    };
    QObject::connect(&controller, &Controller::updated, &tray, sync);
    sync();

    QObject::connect(&app, &QGuiApplication::screenAdded, &controller, &Controller::topologyChanged);
    QObject::connect(&app, &QGuiApplication::screenRemoved, &controller, &Controller::topologyChanged);
    QDBusConnection::systemBus().connect("org.freedesktop.login1", "/org/freedesktop/login1",
        "org.freedesktop.login1.Manager", "PrepareForSleep", &controller, SLOT(sleepChanged(bool)));
    auto handle = [&](const QStringList &args, bool first) {
        if (args.contains("--on")) controller.power(true, true);
        else if (args.contains("--off")) controller.power(false, true);
        else if (!first || args.contains("--show")) panel.present();
        else controller.refresh();
    };
    QObject::connect(&instance, &KDBusService::activateRequested, &app,
        [&](const QStringList &args){ handle(args, false); });
    handle(app.arguments(), true);
    return app.exec();
}

#include "main.moc"
