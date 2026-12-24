// SPDX-License-Identifier: GPL-3.0-or-later

#include "i18n.h"
#include "panel.h"
#include "symbol.h"
#include <QApplication>
#include <QFrame>
#include <QLabel>
#include <QPainter>
#include <QPainterPath>
#include <QPushButton>
#include <QShortcut>
#include <QSlider>
#include <QVBoxLayout>
#include <QWindow>

QIcon ringIcon(QColor color)
{
    QIcon result;
    for (int size : {16, 22, 24, 32, 44, 48, 64, 96, 128}) {
        QPixmap pixmap(size, size);
        pixmap.fill(Qt::transparent);
        QPainter p(&pixmap);
        p.setRenderHint(QPainter::Antialiasing);
        p.scale(size/24., size/24.);
        p.setPen(QPen(color, 2));
        p.drawEllipse(QPointF(12,12), 9, 9);
        QPainterPath disc, shadow;
        disc.addEllipse(QPointF(12,12), 5.6, 5.6);
        shadow.addEllipse(QPointF(15,9), 5, 5);
        p.fillPath(disc.subtracted(shadow), color);
        p.end();
        result.addPixmap(pixmap);
    }
    return result;
}

static void divider(QVBoxLayout *box)
{
    auto line = new QFrame;
    line->setFrameShape(QFrame::HLine);
    line->setFrameShadow(QFrame::Sunken);
    box->addWidget(line);
}

static QPushButton *button(QHBoxLayout *row, const QString &title)
{
    auto b = new QPushButton(title);
    b->setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Preferred);
    row->addWidget(b);
    return b;
}

Panel::Panel(Controller &controller) : controller(controller)
{
    setWindowTitle("MoonHalo");
    auto box = new QVBoxLayout(this);
    box->setSizeConstraint(QLayout::SetFixedSize);
    const int unit = fontMetrics().height();
    box->addStrut(19 * unit);
    box->setContentsMargins(unit, unit, unit, unit);
    box->setSpacing(unit * 2/3);
    auto header = new QHBoxLayout;
    logo = new QLabel;
    header->addWidget(logo);
    auto labels = new QVBoxLayout;
    labels->setSpacing(1);
    auto title = new QLabel("MoonHalo");
    QFont font = title->font();
    font.setBold(true);
    font.setPointSizeF(font.pointSizeF()*1.35);
    title->setFont(font);
    labels->addWidget(title);
    labels->addWidget(new QLabel("BenQ RD280U"));
    header->addLayout(labels, 1);
    box->addLayout(header);
    status = new QLabel;
    box->addWidget(status);
    auto power = new QHBoxLayout;
    on = button(power, I18n::tr("&On"));
    off = button(power, I18n::tr("O&ff"));
    for (auto *b : {on,off}) {
        b->setMinimumHeight(unit*3);
        b->setCheckable(true);
        auto f = b->font();
        f.setBold(true);
        f.setPointSizeF(f.pointSizeF()*1.14);
        b->setFont(f);
    }
    box->addLayout(power);
    divider(box);
    brightness = addSlider(box, I18n::tr("Brightness"), Control::Brightness);
    temperature = addSlider(box, I18n::tr("Color temperature"), Control::Temperature);
    auto mode = new QHBoxLayout;
    mode->addWidget(new QLabel(I18n::tr("Light mode")));
    mode->addStretch();
    modeHint = new QLabel;
    mode->addWidget(modeHint);
    box->addLayout(mode);
    auto modes = new QHBoxLayout;
    partial = button(modes, "270°");
    full = button(modes, "360°");
    partial->setCheckable(true);
    full->setCheckable(true);
    box->addLayout(modes);
    notice = new QLabel;
    notice->setWordWrap(true);
    notice->setMinimumWidth(unit*19);
    box->addWidget(notice);

    connect(on, &QPushButton::clicked, this, [this]{ this->controller.power(true); sync(); });
    connect(off, &QPushButton::clicked, this, [this]{ this->controller.power(false); sync(); });
    connect(partial, &QPushButton::clicked, this, [this]{ this->controller.change(Control::Mode, 270); sync(); });
    connect(full, &QPushButton::clicked, this, [this]{ this->controller.change(Control::Mode, 360); sync(); });
    connect(new QShortcut(Qt::Key_Escape, this), &QShortcut::activated, this, &QWidget::close);
    connect(&controller, &Controller::updated, this, &Panel::sync);
    colors();
    sync();
    if (on->isEnabled()) on->setFocus();
}

Panel::Row Panel::addSlider(QVBoxLayout *box, const QString &name, Control control)
{
    auto group = new QVBoxLayout;
    group->setSpacing(3);
    auto header = new QHBoxLayout;
    auto text = new QLabel;
    auto label = new QLabel(name);
    header->addWidget(label);
    header->addStretch();
    header->addWidget(text);
    group->addLayout(header);
    auto slider = new QSlider(Qt::Horizontal);
    slider->setAccessibleName(name);
    label->setBuddy(slider);
    slider->setPageStep(1);
    group->addWidget(slider);
    box->addLayout(group);
    connect(slider, &QSlider::sliderReleased, this, &Panel::sync, Qt::QueuedConnection);
    connect(slider, &QSlider::valueChanged, this, [=,this](int value) {
        text->setText(I18n::tr("Level %1").arg(value));
        controller.change(control, value);
    });
    return {slider, text};
}

void Panel::updateRow(Row row, int level, int maximum)
{
    if (row.slider->isSliderDown() && controller.connected()) return;
    QSignalBlocker block(row.slider);
    row.slider->setEnabled(level >= 1);
    row.text->setEnabled(level >= 1);
    row.slider->setRange(1, maximum);
    row.slider->setValue(qMax(1, level));
    if (level < 1) {
        row.text->setText(I18n::tr("Unavailable"));
        row.slider->setToolTip({});
        row.slider->setAccessibleDescription({});
        return;
    }
    QString info = I18n::tr("Levels %1 to %2").arg(1).arg(maximum);
    QString label = I18n::tr("Level %1").arg(level);
    if (row.slider == temperature.slider) {
        const auto direction = I18n::tr("Warm → cool");
        info += " · " + direction;
        label = direction + " · " + label;
    }
    row.text->setText(label);
    row.slider->setToolTip(info);
    row.slider->setAccessibleDescription(info);
}

void Panel::sync()
{
    const auto &c = controller;
    const bool available = c.connected();

    status->setText(c.status());
    const auto known = c.reading.power();
    on->setText(known && *known ? I18n::tr("✓  &On") : I18n::tr("&On"));
    off->setText(known && !*known ? I18n::tr("✓  O&ff") : I18n::tr("O&ff"));
    on->setEnabled(available);
    off->setEnabled(available);
    on->setChecked(known && *known);
    off->setChecked(known && !*known);
    if (!c.busy() || !available) {
        updateRow(brightness, c.reading.brightness(), Reading::maxBrightness);
        updateRow(temperature, c.reading.temperature(), Reading::maxTemperature);
    }
    const int mode = c.reading.mode();
    const bool lit = known.value_or(false);
    modeHint->setText(lit ? QString() : known ? I18n::tr("Turn on the light") : I18n::tr("Unavailable"));
    modeHint->setEnabled(false);
    partial->setEnabled(lit);
    full->setEnabled(lit);
    partial->setText(mode == 270 ? "✓  270°" : "270°");
    full->setText(mode == 360 ? "✓  360°" : "360°");
    partial->setChecked(mode == 270);
    full->setChecked(mode == 360);
    notice->setText(c.error);
    notice->setVisible(!c.error.isEmpty());
}

void Panel::present()
{
    showNormal();
    windowHandle()->requestActivate();
    controller.refresh();
}

void Panel::changeEvent(QEvent *event)
{
    QWidget::changeEvent(event);
    if (event->type() == QEvent::PaletteChange || event->type() == QEvent::ApplicationPaletteChange)
        QTimer::singleShot(0, this, &Panel::colors);
}

void Panel::colors()
{
    logo->setPixmap(ringIcon(palette().color(QPalette::Highlight)).pixmap(fontMetrics().height()*3));
    symbol(on, "brightness-high");
    symbol(off, "system-shutdown");
}
