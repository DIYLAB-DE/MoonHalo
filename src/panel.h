// SPDX-License-Identifier: GPL-3.0-or-later

#pragma once

#include "controller.h"
#include <QWidget>

class QLabel;
class QSlider;
class QPushButton;
class QVBoxLayout;

QIcon ringIcon(QColor color);

class Panel : public QWidget {
    Q_OBJECT
public:
    explicit Panel(Controller &controller);
    void present();
    void changeEvent(QEvent *event) override;
private:
    struct Row {
        QSlider *slider;
        QLabel *text;
    };
    void sync();
    void colors();
    Row addSlider(QVBoxLayout *box, const QString &name, Control control);
    void updateRow(Row row, int level, int maximum);
    Controller &controller;
    QLabel *logo, *status, *notice, *modeHint;
    QPushButton *on, *off, *partial, *full;
    Row brightness, temperature;
};
