// Fog / depth buffer / depth of field / camera path controls (Ke)
// Kept out of mainwindow.cpp to avoid merge conflicts with the rest of the sidebar.
#include "mainwindow.h"
#include "settings.h"

#include <QComboBox>
#include <QDir>
#include <QFileDialog>
#include <QHBoxLayout>
#include <QLabel>
#include <QVBoxLayout>
#include <functional>

// Section title + "Visualize Depth Buffer" + fog + DoF + camera path, appended to the sidebar
void MainWindow::addKeControls(QVBoxLayout *vLayout) {
    QFont font;
    font.setPointSize(12);
    font.setBold(true);
    QLabel *title = new QLabel("Fog + Depth of Field");
    title->setFont(font);
    vLayout->addWidget(title);

    QCheckBox *depthBox = new QCheckBox(QStringLiteral("Visualize Depth Buffer"));
    depthBox->setChecked(settings.showDepth);
    connect(depthBox, &QCheckBox::toggled, this, [this](bool on) {
        settings.showDepth = on;
        realtime->settingsChanged();
    });
    vLayout->addWidget(depthBox);

    addFogControls(vLayout);
    addDofControls(vLayout);
    addPathControls(vLayout);
}

// a "label  [slider]  value" row. The slider works in integer ticks;
// `toValue` maps ticks to the real parameter, and `onChange` receives it.
static QWidget *makeSliderRow(const QString &name, int minTick, int maxTick, int initTick,
                              std::function<float(int)> toValue,
                              std::function<void(float)> onChange) {
    QWidget *row = new QWidget();
    QHBoxLayout *layout = new QHBoxLayout(row);
    layout->setContentsMargins(0, 0, 0, 0);
    QLabel *nameLabel = new QLabel(name);
    QSlider *slider = new QSlider(Qt::Orientation::Horizontal);
    slider->setRange(minTick, maxTick);
    QLabel *valueLabel = new QLabel();
    valueLabel->setMinimumWidth(40);
    layout->addWidget(nameLabel);
    layout->addWidget(slider, 1);
    layout->addWidget(valueLabel);

    QObject::connect(slider, &QSlider::valueChanged, row, [=](int tick) {
        float v = toValue(tick);
        valueLabel->setText(QString::number(v, 'g', 3));
        onChange(v);
    });
    slider->setValue(initTick);
    valueLabel->setText(QString::number(toValue(initTick), 'g', 3));
    return row;
}

void MainWindow::addFogControls(QVBoxLayout *vLayout) {
    QCheckBox *fogBox = new QCheckBox(QStringLiteral("Fog"));
    fogBox->setChecked(settings.fogEnabled);
    connect(fogBox, &QCheckBox::toggled, this, [this](bool on) {
        settings.fogEnabled = on;
        realtime->settingsChanged();
    });

    QComboBox *modeBox = new QComboBox();
    modeBox->addItems({"Linear", "Exponential", "Exponential²"});
    modeBox->setCurrentIndex(settings.fogMode);
    connect(modeBox, &QComboBox::currentIndexChanged, this, [this](int i) {
        settings.fogMode = i;
        realtime->settingsChanged();
    });

    struct Preset { const char *name; float r, g, b; };
    static const Preset presets[] = {
        {"Night Blue",   0.01f, 0.015f, 0.035f},
        {"Moonlit Grey", 0.45f, 0.48f, 0.55f},
        {"White",        0.85f, 0.85f, 0.88f},
        {"Black",        0.0f,  0.0f,  0.0f},
    };
    QComboBox *colorBox = new QComboBox();
    for (const Preset &p : presets) colorBox->addItem(p.name);
    connect(colorBox, &QComboBox::currentIndexChanged, this, [this](int i) {
        settings.fogColor[0] = presets[i].r;
        settings.fogColor[1] = presets[i].g;
        settings.fogColor[2] = presets[i].b;
        realtime->settingsChanged();
    });

    auto update = [this] { realtime->settingsChanged(); };
    QWidget *densityRow = makeSliderRow("Density", 0, 200, int(settings.fogDensity * 1000),
        [](int t) { return t / 1000.f; },
        [update](float v) { settings.fogDensity = v; update(); });
    QWidget *startRow = makeSliderRow("Start", 0, 100, int(settings.fogStart),
        [](int t) { return float(t); },
        [update](float v) { settings.fogStart = v; update(); });
    QWidget *endRow = makeSliderRow("End", 0, 100, int(settings.fogEnd),
        [](int t) { return float(t); },
        [update](float v) { settings.fogEnd = v; update(); });

    vLayout->addWidget(fogBox);
    vLayout->addWidget(modeBox);
    vLayout->addWidget(colorBox);
    vLayout->addWidget(densityRow);
    vLayout->addWidget(startRow);
    vLayout->addWidget(endRow);
}

void MainWindow::addDofControls(QVBoxLayout *vLayout) {
    QCheckBox *dofBox = new QCheckBox(QStringLiteral("Depth of Field"));
    dofBox->setChecked(settings.dofEnabled);
    connect(dofBox, &QCheckBox::toggled, this, [this](bool on) {
        settings.dofEnabled = on;
        realtime->settingsChanged();
    });
    QCheckBox *cocBox = new QCheckBox(QStringLiteral("Visualize CoC (red = near, blue = far)"));
    cocBox->setChecked(settings.showCoC);
    connect(cocBox, &QCheckBox::toggled, this, [this](bool on) {
        settings.showCoC = on;
        realtime->settingsChanged();
    });

    auto update = [this] { realtime->settingsChanged(); };
    QWidget *focusRow = makeSliderRow("Focus", 1, 120, int(settings.focusDist * 2),
        [](int t) { return t / 2.f; },
        [update](float v) { settings.focusDist = v; update(); });
    QWidget *apertureRow = makeSliderRow("Aperture", 0, 50, int(settings.aperture * 10),
        [](int t) { return t / 10.f; },
        [update](float v) { settings.aperture = v; update(); });
    QWidget *maxBlurRow = makeSliderRow("Max Blur", 0, 40, int(settings.maxBlur),
        [](int t) { return float(t); },
        [update](float v) { settings.maxBlur = v; update(); });
    QWidget *stepRow = makeSliderRow("Sample Step", 2, 30, int(settings.dofSampleStep * 10),
        [](int t) { return t / 10.f; },
        [update](float v) { settings.dofSampleStep = v; update(); });

    vLayout->addWidget(dofBox);
    vLayout->addWidget(cocBox);
    vLayout->addWidget(focusRow);
    vLayout->addWidget(apertureRow);
    vLayout->addWidget(maxBlurRow);
    vLayout->addWidget(stepRow);
}

void MainWindow::addPathControls(QVBoxLayout *vLayout) {
    QFont font;
    font.setPointSize(12);
    font.setBold(true);
    QLabel *title = new QLabel("Camera Path");
    title->setFont(font);

    // Two buttons side by side
    auto buttonRow = [](QPushButton *a, QPushButton *b) {
        QWidget *row = new QWidget();
        QHBoxLayout *l = new QHBoxLayout(row);
        l->setContentsMargins(0, 0, 0, 0);
        l->addWidget(a);
        l->addWidget(b);
        return row;
    };

    QPushButton *loadBtn = new QPushButton("Load Path");
    QPushButton *saveBtn = new QPushButton("Save Path");
    QPushButton *keyBtn = new QPushButton("Add Keyframe (K)");
    QPushButton *clearBtn = new QPushButton("Clear");
    QPushButton *playBtn = new QPushButton("Play (P)");
    QPushButton *resetBtn = new QPushButton("Reset");
    QLabel *status = new QLabel("Keyframes: 0");

    const QString pathDir = QDir::currentPath() + QDir::separator() + "scenefiles"
                            + QDir::separator() + "paths";
    connect(loadBtn, &QPushButton::clicked, this, [=] {
        QString f = QFileDialog::getOpenFileName(this, tr("Load Camera Path"), pathDir,
                                                 tr("Camera Paths (*.json)"));
        if (!f.isEmpty()) realtime->loadCameraPath(f.toStdString());
    });
    connect(saveBtn, &QPushButton::clicked, this, [=] {
        QString f = QFileDialog::getSaveFileName(this, tr("Save Camera Path"), pathDir,
                                                 tr("Camera Paths (*.json)"));
        if (!f.isEmpty()) realtime->saveCameraPath(f.toStdString());
    });
    connect(keyBtn, &QPushButton::clicked, this, [this] { realtime->addPathKeyframe(); });
    connect(clearBtn, &QPushButton::clicked, this, [this] { realtime->clearCameraPath(); });
    connect(playBtn, &QPushButton::clicked, this, [this] { realtime->togglePathPlayback(); });
    connect(resetBtn, &QPushButton::clicked, this, [this] { realtime->resetCameraPath(); });

    realtime->onPathChanged = [=](int n, bool playing) {
        status->setText(QString("Keyframes: %1%2").arg(n).arg(playing ? "  (playing)" : ""));
        playBtn->setText(playing ? "Pause (P)" : "Play (P)");
    };

    auto checkbox = [this](const QString &text, bool &setting) {
        QCheckBox *box = new QCheckBox(text);
        box->setChecked(setting);
        connect(box, &QCheckBox::toggled, this, [this, &setting](bool on) {
            setting = on;
            realtime->settingsChanged();
        });
        return box;
    };

    auto update = [this] { realtime->settingsChanged(); };
    QWidget *durationRow = makeSliderRow("Duration (s)", 2, 60, int(settings.pathDuration),
        [](int t) { return float(t); },
        [update](float v) { settings.pathDuration = v; update(); });

    vLayout->addWidget(title);
    vLayout->addWidget(buttonRow(loadBtn, saveBtn));
    vLayout->addWidget(buttonRow(keyBtn, clearBtn));
    vLayout->addWidget(buttonRow(playBtn, resetBtn));
    vLayout->addWidget(status);
    vLayout->addWidget(checkbox("Loop (closed path)", settings.pathLoop));
    vLayout->addWidget(checkbox("Constant speed (arc length)", settings.pathConstantSpeed));
    vLayout->addWidget(checkbox("DoF focuses on path target", settings.pathAutoFocus));
    vLayout->addWidget(durationRow);
}
