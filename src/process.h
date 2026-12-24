// SPDX-License-Identifier: GPL-3.0-or-later

#pragma once

#include <QProcess>
#include <QTimer>

struct Result {
    int code = 0;
    QString out, err;
    bool timeout = false, missing = false;
    bool ok() const { return !timeout && !missing && code == 0; }
    QString help() const;
};

class Runner : public QObject {
    Q_OBJECT
public:
    virtual void run(const QStringList &args) = 0;
signals:
    void done(const Result &result);
};

class Process final : public Runner {
public:
    explicit Process(const QString &program = "ddcutil", int timeoutMs = 9000);
    void run(const QStringList &args) override;
private:
    void finish(int code, bool missing = false);
    QProcess process;
    QTimer watchdog;
    bool timedOut = false;
};
