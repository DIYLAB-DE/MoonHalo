// SPDX-License-Identifier: GPL-3.0-or-later

#include "i18n.h"
#include "process.h"
#include <QRegularExpression>

static QString fragment(const Result &result)
{
    static const QRegularExpression errors(
        R"(permission denied|access denied|insufficient permissions|operation not permitted|device or resource busy|resource temporarily unavailable|busy|locked|timed out|timeout|no /dev/i2c devices exist|display not found|no display|not detected|not supported|unsupported|invalid value|retries exceeded|I2C failure|input/output error|DDC communication failed|DDC communication failed for monitor|no monitor|no displays found)",
        QRegularExpression::CaseInsensitiveOption);
    return errors.match(result.err + "\n" + result.out).captured(0);
}

QString Result::help() const
{
    if (missing) return I18n::tr("Cannot start ddcutil. Check the installation and PATH.");
    const QString message = fragment(*this).toLower();
    if (timeout || message.contains("timed out") || message == "timeout")
        return I18n::tr("Timed out. Wake the monitor and reopen MoonHalo.");
    if (message.contains("permission") || message.contains("denied") || message.contains("permitted"))
        return I18n::tr("Cannot access I²C. Check permissions for /dev/i2c-*.");
    if (message.contains("busy") || message.contains("locked") || message.contains("temporarily"))
        return I18n::tr("DDC bus busy. Close other monitor control apps and try again.");
    return I18n::tr("Cannot reach the RD280U. Check the cable and DDC/CI.");
}

Process::Process(const QString &program, int timeoutMs)
{
    process.setProgram(program);
    auto env = QProcessEnvironment::systemEnvironment();
    env.insert("LC_ALL", "C");
    process.setProcessEnvironment(env);
    watchdog.setSingleShot(true);
    watchdog.setInterval(timeoutMs);
    connect(&watchdog, &QTimer::timeout, this, [this] {
        timedOut = true;
        process.kill();
    });
    connect(&process, &QProcess::errorOccurred, this, [this](QProcess::ProcessError e) {
        if (e == QProcess::FailedToStart) finish(-1, true);
    });
    connect(&process, &QProcess::finished, this, [this](int code, QProcess::ExitStatus status) {
        finish(status == QProcess::NormalExit ? code : -1);
    });
}

void Process::run(const QStringList &args)
{
    Q_ASSERT(!args.isEmpty() && process.state() == QProcess::NotRunning);
    timedOut = false;
    process.setArguments(args);
    watchdog.start();
    process.start(QIODevice::ReadOnly);
}

void Process::finish(int code, bool missing)
{
    watchdog.stop();
    const Result result{code, QString::fromUtf8(process.readAllStandardOutput()),
        QString::fromUtf8(process.readAllStandardError()), timedOut, missing};
    emit done(result);
}
