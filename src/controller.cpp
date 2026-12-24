// SPDX-License-Identifier: GPL-3.0-or-later

#include "i18n.h"
#include "controller.h"
#include <algorithm>

Controller::Controller(Runner &runner) : runner(runner)
{
    connect(&runner, &Runner::done, this, [this](const Result &result) {
        auto next = std::move(continuation);
        next(result);
    }, Qt::QueuedConnection);
    debounce.setSingleShot(true);
    debounce.setInterval(200);
    connect(&debounce, &QTimer::timeout, this, [this] {
        for (auto i = desired.cbegin(); i != desired.cend(); ++i)
            jobs.enqueue({Adjust, i.key(), i.value()});
        desired.clear();
        pump();
    });
    reconnect.setSingleShot(true);
    connect(&reconnect, &QTimer::timeout, this, [this] {
        if (!connected() && !asleep && jobs.isEmpty()) {
            jobs.enqueue({Refresh});
            pump();
        }
    });
}

QString Controller::status() const
{
    if (!connected()) return running ? I18n::tr("Detecting monitor…") : I18n::tr("Disconnected");
    if (const auto on = reading.power())
        return *on ? I18n::tr("Read from monitor – On") : I18n::tr("Read from monitor – Off");
    if (lastSent) return *lastSent ? I18n::tr("Last sent – On") : I18n::tr("Last sent – Off");
    return I18n::tr("Connected · Power state unknown");
}

void Controller::refresh()
{
    if (asleep) return;
    attempts = 0;
    reconnect.stop();
    if (running && active.kind == Refresh && activeGeneration == generation && jobs.isEmpty()) return;
    for (const auto &job : std::as_const(jobs)) if (job.kind == Refresh) return;
    jobs.enqueue({Refresh});
    pump();
}

void Controller::cancel()
{
    ++generation;
    debounce.stop();
    desired.clear();
    jobs.clear();
    reconnect.stop();
}

void Controller::clearState()
{
    device.reset();
    reading = {};
    lastSent.reset();
}

void Controller::sleepChanged(bool sleeping)
{
    asleep = sleeping;
    cancel();
    clearState();
    attempts = 0;
    if (!asleep) reconnect.start(900);
    emit updated();
}

void Controller::topologyChanged()
{
    if (!asleep) sleepChanged(false);
}

void Controller::power(bool on, bool shortcut)
{
    if (asleep || (!connected() && !shortcut)) return;
    // A power action supersedes pending changes, including in-flight preflight reads.
    cancel();
    jobs.enqueue({Switch, Control::Brightness, on ? 0x20 : 0x10});
    pump();
}

void Controller::change(Control control, int value)
{
    if (!connected()) return;
    // Keep slider changes that arrive during readback.
    // The encoder checks the latest reading immediately before each write.
    jobs.removeIf([=](const Job &j){ return j.kind == Adjust && j.control == control; });
    desired[control] = value;
    debounce.start();
}

void Controller::pump()
{
    if (running || asleep || jobs.isEmpty()) return;
    active = jobs.dequeue();
    activeGeneration = generation;
    running = true;
    if (active.kind != Check) error.clear();
    // Check the monitor identity again even when the bus number still exists.
    run({"detect", "--terse"}, [this](Result r){ afterDetect(r); });
    emit updated();
}

void Controller::run(const QStringList &args, std::function<void(Result)> next)
{
    Q_ASSERT(!args.isEmpty());
    continuation = [this, token = generation, next = std::move(next)](Result r) {
        if (token != generation) finish();
        else next(std::move(r));
    };
    runner.run(args);
}

void Controller::finish()
{
    running = false;
    pump();
    emit updated();
}

void Controller::lost(QString message, bool retry)
{
    cancel();
    clearState();
    error = message;
    if (retry && !asleep && attempts < 3) {
        constexpr int delay[] = {2000, 10000, 30000};
        reconnect.start(delay[attempts++]);
    }
    finish();
}

void Controller::afterDetect(const Result &result)
{
    if (!result.ok()) {
        lost(result.help(), !result.missing);
        return;
    }
    const auto found = detect(result.out);
    if (!found.selected) {
        lost(found.problem, true);
        return;
    }
    if (device && device != found.selected) {
        lost(I18n::tr("Monitor or connection changed. The command was discarded. Detecting again."), true);
        return;
    }
    device = found.selected;
    attempts = 0;
    reconnect.stop();
    if (active.kind == Check) {
        finish();
    } else if (active.kind == Switch) {
        send(Register::D7, active.desired);
    } else {
        const bool pair = active.kind == Adjust && active.control != Control::Mode;
        read(pair ? Register::D9 : Register::D7);
        emit updated();
    }
}

void Controller::read(Register reg)
{
    run(getArgs(*device, reg), [this, reg](Result r) {
        const int raw = r.ok() ? rawValue(reg, r.out) : -1;
        if (reg == Register::D7) reading.d7 = raw;
        else reading.d9 = raw;

        if (active.kind == Refresh || active.kind == Switch) {
            if (r.timeout || r.missing) error = r.help();
            if (reg == Register::D7) {
                read(Register::D9);
                return;
            }
            if (reading.d7 < 0 && reading.d9 < 0 && error.isEmpty())
                error = I18n::tr("No response. You can still turn the light on and off when the monitor is detected.");
            // Check for disconnection separately. Power does not require readback.
            if (!error.isEmpty()) jobs.enqueue({Check});
            finish();
            return;
        }

        if (desired.contains(active.control) || std::any_of(jobs.cbegin(), jobs.cend(), [this](const Job &j) {
                return j.kind == Adjust && j.control == active.control;
            })) {
            finish();
            return;
        }
        const int value = reading.encode(active.control, active.desired);
        if (value < 0) {
            error = I18n::tr("Cannot verify the current setting. Reopen MoonHalo to read it again.");
            if (raw < 0) jobs.enqueue({Check});
            finish();
        } else if (value == raw) {
            finish();
        } else {
            send(reg, value);
        }
    });
}

void Controller::send(Register reg, int value)
{
    run(setArgs(*device, reg, value), [this, reg, value](Result r) {
        if (!r.ok()) {
            lost(r.help(), !r.missing);
            return;
        }
        // Only highlight a state after a fresh reading.
        if (reg == Register::D7) reading.d7 = -1;
        else reading.d9 = -1;
        if (active.kind == Switch) {
            lastSent = (value == 0x20);
            read(Register::D7);
            return;
        }
        run(getArgs(*device, reg), [this, reg, value](Result feedback) {
            const int raw = feedback.ok() ? rawValue(reg, feedback.out) : -1;
            if (reg == Register::D7) reading.d7 = raw;
            else reading.d9 = raw;
            if (raw != value)
                error = I18n::tr("Unexpected readback. Check the setting in the monitor menu.");
            if (raw < 0) jobs.enqueue({Check});
            finish();
        });
    });
}
