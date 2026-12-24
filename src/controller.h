// SPDX-License-Identifier: GPL-3.0-or-later

#pragma once

#include "codec.h"
#include "ddc.h"
#include "process.h"
#include <QMap>
#include <QQueue>
#include <functional>

class Controller : public QObject {
    Q_OBJECT
public:
    explicit Controller(Runner &runner);
    Reading reading;
    QString error;
    std::optional<bool> lastSent;
    bool connected() const { return device.has_value(); }
    bool busy() const { return running || !jobs.isEmpty() || debounce.isActive(); }
    QString status() const;

    void refresh();
    void power(bool on, bool shortcut = false);
    void change(Control control, int desired);

public slots:
    void sleepChanged(bool asleep);
    void topologyChanged();
signals:
    void updated();
private:
    enum Kind { Refresh, Switch, Adjust, Check };
    struct Job {
        Kind kind;
        Control control = Control::Brightness;
        int desired = -1;
    };
    void pump();
    void afterDetect(const Result &result);
    void read(Register reg);
    void send(Register reg, int value);
    void finish();
    void lost(QString message, bool retry);
    void clearState();
    void cancel();
    void run(const QStringList &args, std::function<void(Result)> next);

    Runner &runner;
    std::optional<Device> device;
    QTimer debounce, reconnect;
    QQueue<Job> jobs;
    QMap<Control,int> desired;
    Job active{Refresh};
    bool running = false, asleep = false;
    quint64 generation = 0, activeGeneration = 0;
    int attempts = 0;
    std::function<void(Result)> continuation;
};
