#include "mainwindow.h"
#include "settings.h"

#include <QHBoxLayout>
#include <QVBoxLayout>
#include <QFileDialog>
#include <QSettings>
#include <QLabel>
#include <QGroupBox>
#include <QScrollArea>
#include <QJsonDocument>
#include <QJsonObject>
#include <iostream>
#include <cmath>

void MainWindow::initialize() {
    realtime = new Realtime;
    aspectRatioWidget = new AspectRatioWidget(this);
    aspectRatioWidget->setAspectWidget(realtime, 3.f/4.f);
    QHBoxLayout *hLayout = new QHBoxLayout; // horizontal alignment
    QVBoxLayout *vLayout = new QVBoxLayout(); // vertical alignment
    vLayout->setAlignment(Qt::AlignTop);
    hLayout->addWidget(aspectRatioWidget, 1);
    this->setLayout(hLayout);

    // Create labels in sidebox
    QFont font;
    font.setPointSize(12);
    font.setBold(true);
    QLabel *tesselation_label = new QLabel(); // Parameters label
    tesselation_label->setText("Tesselation");
    tesselation_label->setFont(font);
    QLabel *camera_label = new QLabel(); // Camera label
    camera_label->setText("Camera");
    camera_label->setFont(font);

    // From old Project 6
    // QLabel *filters_label = new QLabel(); // Filters label
    // filters_label->setText("Filters");
    // filters_label->setFont(font);
    QLabel *param1_label = new QLabel(); // Parameter 1 label
    param1_label->setText("Parameter 1:");
    QLabel *param2_label = new QLabel(); // Parameter 2 label
    param2_label->setText("Parameter 2:");
    QLabel *near_label = new QLabel(); // Near plane label
    near_label->setText("Near Plane:");
    QLabel *far_label = new QLabel(); // Far plane label
    far_label->setText("Far Plane:");


    // From old Project 6
    // // Create checkbox for per-pixel filter
    // filter1 = new QCheckBox();
    // filter1->setText(QStringLiteral("Per-Pixel Filter"));
    // filter1->setChecked(false);
    // // Create checkbox for kernel-based filter
    // filter2 = new QCheckBox();
    // filter2->setText(QStringLiteral("Kernel-Based Filter"));
    // filter2->setChecked(false);

    // Create file uploader for scene file
    uploadFile = new QPushButton();
    uploadFile->setText(QStringLiteral("Upload Scene File"));
    
    saveImage = new QPushButton();
    saveImage->setText(QStringLiteral("Save Image"));

    // Creates the boxes containing the parameter sliders and number boxes
    QGroupBox *p1Layout = new QGroupBox(); // horizonal slider 1 alignment
    QHBoxLayout *l1 = new QHBoxLayout();
    QGroupBox *p2Layout = new QGroupBox(); // horizonal slider 2 alignment
    QHBoxLayout *l2 = new QHBoxLayout();

    // Create slider controls to control parameters
    p1Slider = new QSlider(Qt::Orientation::Horizontal); // Parameter 1 slider
    p1Slider->setTickInterval(1);
    p1Slider->setMinimum(1);
    p1Slider->setMaximum(25);
    p1Slider->setValue(1);

    p1Box = new QSpinBox();
    p1Box->setMinimum(1);
    p1Box->setMaximum(25);
    p1Box->setSingleStep(1);
    p1Box->setValue(1);

    p2Slider = new QSlider(Qt::Orientation::Horizontal); // Parameter 2 slider
    p2Slider->setTickInterval(1);
    p2Slider->setMinimum(1);
    p2Slider->setMaximum(25);
    p2Slider->setValue(1);

    p2Box = new QSpinBox();
    p2Box->setMinimum(1);
    p2Box->setMaximum(25);
    p2Box->setSingleStep(1);
    p2Box->setValue(1);

    // Adds the slider and number box to the parameter layouts
    l1->addWidget(p1Slider);
    l1->addWidget(p1Box);
    p1Layout->setLayout(l1);

    l2->addWidget(p2Slider);
    l2->addWidget(p2Box);
    p2Layout->setLayout(l2);

    // Creates the boxes containing the camera sliders and number boxes
    QGroupBox *nearLayout = new QGroupBox(); // horizonal near slider alignment
    QHBoxLayout *lnear = new QHBoxLayout();
    QGroupBox *farLayout = new QGroupBox(); // horizonal far slider alignment
    QHBoxLayout *lfar = new QHBoxLayout();

    // Create slider controls to control near/far planes
    nearSlider = new QSlider(Qt::Orientation::Horizontal); // Near plane slider
    nearSlider->setTickInterval(1);
    nearSlider->setMinimum(1);
    nearSlider->setMaximum(1000);
    nearSlider->setValue(10);

    nearBox = new QDoubleSpinBox();
    nearBox->setMinimum(0.01f);
    nearBox->setMaximum(10.f);
    nearBox->setSingleStep(0.1f);
    nearBox->setValue(0.1f);

    farSlider = new QSlider(Qt::Orientation::Horizontal); // Far plane slider
    farSlider->setTickInterval(1);
    farSlider->setMinimum(1000);
    farSlider->setMaximum(10000);
    farSlider->setValue(10000);

    farBox = new QDoubleSpinBox();
    farBox->setMinimum(10.f);
    farBox->setMaximum(100.f);
    farBox->setSingleStep(0.1f);
    farBox->setValue(100.f);

    // Adds the slider and number box to the parameter layouts
    lnear->addWidget(nearSlider);
    lnear->addWidget(nearBox);
    nearLayout->setLayout(lnear);

    lfar->addWidget(farSlider);
    lfar->addWidget(farBox);
    farLayout->setLayout(lfar);

    // Shadows
    QLabel *shadows_label = new QLabel("Shadows");
    shadows_label->setFont(font);

    shadowsBox = new QCheckBox("Enable shadows");
    shadowsBox->setChecked(settings.shadowsEnabled);

    QGroupBox *pcfLayout = new QGroupBox();
    QHBoxLayout *lpcf = new QHBoxLayout();
    QGroupBox *softnessLayout = new QGroupBox();
    QHBoxLayout *lsoftness = new QHBoxLayout();
    QGroupBox *mapSizeLayout = new QGroupBox();
    QHBoxLayout *lmapSize = new QHBoxLayout();
    QGroupBox *biasLayout = new QGroupBox();
    QHBoxLayout *lbias = new QHBoxLayout();

    pcfSlider = new QSlider(Qt::Horizontal);
    pcfSlider->setRange(0, 6);
    pcfSlider->setValue(settings.pcfRadius);

    softnessSlider = new QSlider(Qt::Horizontal);
    softnessSlider->setRange(0, 200);
    softnessSlider->setValue(int(std::lround(settings.shadowSoftness * 100)));

    mapSizeSlider = new QSlider(Qt::Horizontal);
    mapSizeSlider->setRange(8, 12);
    mapSizeSlider->setValue(int(std::lround(std::log2(settings.shadowMapSize))));

    biasSlider = new QSlider(Qt::Horizontal);
    biasSlider->setRange(0, 500);
    biasSlider->setValue(int(std::lround(settings.shadowBias * 10000)));

    pcfBox = new QSpinBox();
    pcfBox->setRange(0, 6);
    pcfBox->setValue(settings.pcfRadius);

    softnessBox = new QDoubleSpinBox();
    softnessBox->setRange(0.0, 2.0);
    softnessBox->setSingleStep(0.01);
    softnessBox->setValue(settings.shadowSoftness);

    // only powers of two make sense, so this box just displays the slider's value
    mapSizeBox = new QSpinBox();
    mapSizeBox->setRange(256, 4096);
    mapSizeBox->setValue(settings.shadowMapSize);
    mapSizeBox->setReadOnly(true);
    mapSizeBox->setButtonSymbols(QAbstractSpinBox::NoButtons);

    biasBox = new QDoubleSpinBox();
    biasBox->setDecimals(4);
    biasBox->setRange(0.0, 0.05);
    biasBox->setSingleStep(0.0001);
    biasBox->setValue(settings.shadowBias);

    lpcf->addWidget(pcfSlider);
    lpcf->addWidget(pcfBox);
    pcfLayout->setLayout(lpcf);

    lsoftness->addWidget(softnessSlider);
    lsoftness->addWidget(softnessBox);
    softnessLayout->setLayout(lsoftness);

    lmapSize->addWidget(mapSizeSlider);
    lmapSize->addWidget(mapSizeBox);
    mapSizeLayout->setLayout(lmapSize);

    lbias->addWidget(biasSlider);
    lbias->addWidget(biasBox);
    biasLayout->setLayout(lbias);

        // sarah
    // normal and bump map
    QLabel *mapping_label = new QLabel();
    mapping_label->setText("Water Mapping");
    mapping_label->setFont(font);
    normalMapping = new QCheckBox("Normal Mapping");
    normalMapping->setChecked(settings.useNormalMapping);
    bumpMapping = new QCheckBox("Bump Mapping");
    bumpMapping->setChecked(settings.useBumpMapping);

    // scrolling textures
    QLabel *scroll_label = new QLabel();
    scroll_label->setText("Scroll Type");
    scroll_label->setFont(font);
    simpleScroll = new QCheckBox("Simple");
    simpleScroll->setChecked(settings.useSimpleScroll);
    complexScroll = new QCheckBox("Complex");
    complexScroll->setChecked(settings.useComplexScroll);

    vLayout->addWidget(uploadFile);
    vLayout->addWidget(saveImage);
    vLayout->addWidget(tesselation_label);
    vLayout->addWidget(param1_label);
    vLayout->addWidget(p1Layout);
    vLayout->addWidget(param2_label);
    vLayout->addWidget(p2Layout);
    vLayout->addWidget(camera_label);
    vLayout->addWidget(near_label);
    vLayout->addWidget(nearLayout);
    vLayout->addWidget(far_label);
    vLayout->addWidget(farLayout);

    vLayout->addWidget(mapping_label);
    vLayout->addWidget(normalMapping);
    vLayout->addWidget(bumpMapping);
    vLayout->addWidget(scroll_label);
    vLayout->addWidget(simpleScroll);
    vLayout->addWidget(complexScroll);
    vLayout->addWidget(shadows_label);
    vLayout->addWidget(shadowsBox);
    vLayout->addWidget(new QLabel("PCF radius (0 = hard):"));
    vLayout->addWidget(pcfLayout);
    vLayout->addWidget(new QLabel("Softness:"));
    vLayout->addWidget(softnessLayout);
    vLayout->addWidget(new QLabel("Shadow map size:"));
    vLayout->addWidget(mapSizeLayout);
    vLayout->addWidget(new QLabel("Bias:"));
    vLayout->addWidget(biasLayout);

    //HDR widget
    QLabel *hdr_label = new QLabel("HDR + Bloom");
    hdr_label->setFont(font);
    hdrBox = new QCheckBox("Tone mapping");
    hdrBox->setChecked(settings.hdr);

    QGroupBox *exposureLayout = new QGroupBox();
    QHBoxLayout *lexp = new QHBoxLayout();
    exposureSlider = new QSlider(Qt::Horizontal);
    exposureSlider->setRange(1, 1000);
    exposureSlider->setValue(int(std::lround(settings.exposure * 100)));
    exposureBox = new QDoubleSpinBox();
    exposureBox->setRange(0.01, 10.0);
    exposureBox->setSingleStep(0.1);
    exposureBox->setValue(settings.exposure);
    lexp->addWidget(exposureSlider);
    lexp->addWidget(exposureBox);
    exposureLayout->setLayout(lexp);

    //Bloom
    bloomBox = new QCheckBox("Bloom");
    bloomBox->setChecked(settings.bloom);

    vLayout->addWidget(hdr_label);
    vLayout->addWidget(hdrBox);
    vLayout->addWidget(new QLabel("Exposure:"));
    vLayout->addWidget(exposureLayout);
    vLayout->addWidget(bloomBox);

    //Instancing
    QLabel *inst_label = new QLabel("Instancing");
    inst_label->setFont(font);
    instancingBox = new QCheckBox("Instanced rendering");
    instancingBox->setChecked(settings.instancing);

    QGroupBox *lanternLayout = new QGroupBox();
    QHBoxLayout *llan = new QHBoxLayout();
    lanternSlider = new QSlider(Qt::Horizontal);
    lanternSlider->setRange(0, 3000);
    lanternSlider->setValue(settings.lanternCount);
    lanternBox = new QSpinBox();
    lanternBox->setRange(0, 3000);
    lanternBox->setValue(settings.lanternCount);
    llan->addWidget(lanternSlider);
    llan->addWidget(lanternBox);
    lanternLayout->setLayout(llan);

    vLayout->addWidget(inst_label);
    vLayout->addWidget(instancingBox);
    vLayout->addWidget(new QLabel("Generated lanterns:"));
    vLayout->addWidget(lanternLayout);

    // Fog / depth buffer / DoF / camera path (Ke)
    addKeControls(vLayout);

    // From old Project 6
    // vLayout->addWidget(filters_label);
    // vLayout->addWidget(filter1);
    // vLayout->addWidget(filter2);

    // put the sidebar in a scroll area so bias fits on the screen
    QWidget *sidebar = new QWidget();
    sidebar->setLayout(vLayout);
    QScrollArea *sidebarScroll = new QScrollArea();
    sidebarScroll->setWidget(sidebar);
    sidebarScroll->setWidgetResizable(true);
    sidebarScroll->setHorizontalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
    sidebarScroll->setFrameShape(QFrame::NoFrame);
    sidebarScroll->setMinimumWidth(sidebar->sizeHint().width() + 20);
    // index 0 keeps the sidebar on the left
    hLayout->insertWidget(0, sidebarScroll);

    connectUIElements();

    // Set default values of 5 for tesselation parameters
    onValChangeP1(5);
    onValChangeP2(5);

    // Set default values for near and far planes
    onValChangeNearBox(0.1f);
    //change from 10 to 100 for final
    onValChangeFarBox(100.f);
}

void MainWindow::finish() {
    realtime->finish();
    delete(realtime);
}

void MainWindow::connectUIElements() {
    // From old Project 6
    //connectPerPixelFilter();
    //connectKernelBasedFilter();
    connectUploadFile();
    connectSaveImage();
    connectParam1();
    connectParam2();
    connectNear();
    connectFar();
    connectShadows();
    connectHdrBloomInstancing();

    // sarah
    connect(normalMapping, &QCheckBox::toggled, this, &MainWindow::onNormalMappingChanged);
    connect(bumpMapping, &QCheckBox::toggled, this, &MainWindow::onBumpMappingChanged);
    connect(simpleScroll, &QCheckBox::toggled, this, &MainWindow::onSimpleScrollChanged);
    connect(complexScroll, &QCheckBox::toggled, this, &MainWindow::onComplexScrollChanged);
}


// From old Project 6
// void MainWindow::connectPerPixelFilter() {
//     connect(filter1, &QCheckBox::clicked, this, &MainWindow::onPerPixelFilter);
// }
// void MainWindow::connectKernelBasedFilter() {
//     connect(filter2, &QCheckBox::clicked, this, &MainWindow::onKernelBasedFilter);
// }

void MainWindow::connectUploadFile() {
    connect(uploadFile, &QPushButton::clicked, this, &MainWindow::onUploadFile);
}

void MainWindow::connectSaveImage() {
    connect(saveImage, &QPushButton::clicked, this, &MainWindow::onSaveImage);
}

void MainWindow::connectParam1() {
    connect(p1Slider, &QSlider::valueChanged, this, &MainWindow::onValChangeP1);
    connect(p1Box, static_cast<void(QSpinBox::*)(int)>(&QSpinBox::valueChanged),
            this, &MainWindow::onValChangeP1);
}

void MainWindow::connectParam2() {
    connect(p2Slider, &QSlider::valueChanged, this, &MainWindow::onValChangeP2);
    connect(p2Box, static_cast<void(QSpinBox::*)(int)>(&QSpinBox::valueChanged),
            this, &MainWindow::onValChangeP2);
}

void MainWindow::connectNear() {
    connect(nearSlider, &QSlider::valueChanged, this, &MainWindow::onValChangeNearSlider);
    connect(nearBox, static_cast<void(QDoubleSpinBox::*)(double)>(&QDoubleSpinBox::valueChanged),
            this, &MainWindow::onValChangeNearBox);
}

void MainWindow::connectFar() {
    connect(farSlider, &QSlider::valueChanged, this, &MainWindow::onValChangeFarSlider);
    connect(farBox, static_cast<void(QDoubleSpinBox::*)(double)>(&QDoubleSpinBox::valueChanged),
            this, &MainWindow::onValChangeFarBox);
}

// From old Project 6
// void MainWindow::onPerPixelFilter() {
//     settings.perPixelFilter = !settings.perPixelFilter;
//     realtime->settingsChanged();
// }
// void MainWindow::onKernelBasedFilter() {
//     settings.kernelBasedFilter = !settings.kernelBasedFilter;
//     realtime->settingsChanged();
// }

void MainWindow::onUploadFile() {
    // Get abs path of scene file
    QString configFilePath = QFileDialog::getOpenFileName(this, tr("Upload File"),
                                                          QDir::currentPath()
                                                              .append(QDir::separator())
                                                              .append("scenefiles")
                                                              .append(QDir::separator())
                                                              .append("final"), tr("Scene Files (*.json)"));
    if (configFilePath.isNull()) {
        std::cout << "Failed to load null scenefile." << std::endl;
        return;
    }

    // Ke: camera path files are JSON too. If one is picked here by mistake,
    // load it as a camera path instead of failing to parse it as a scene.
    QFile peek(configFilePath);
    if (peek.open(QIODevice::ReadOnly)) {
        QJsonObject root = QJsonDocument::fromJson(peek.readAll()).object();
        if (root.contains("keyframes") && !root.contains("globalData")) {
            std::cout << "\"" << configFilePath.toStdString()
                      << "\" is a camera path, loading it as one." << std::endl;
            realtime->loadCameraPath(configFilePath.toStdString());
            return;
        }
    }

    settings.sceneFilePath = configFilePath.toStdString();

    std::cout << "Loaded scenefile: \"" << configFilePath.toStdString() << "\"." << std::endl;

    realtime->sceneChanged();
}

void MainWindow::onSaveImage() {
    if (settings.sceneFilePath.empty()) {
        std::cout << "No scene file loaded." << std::endl;
        return;
    }
    std::string sceneName = settings.sceneFilePath.substr(0, settings.sceneFilePath.find_last_of("."));
    sceneName = sceneName.substr(sceneName.find_last_of("/")+1);
    QString filePath = QFileDialog::getSaveFileName(this, tr("Save Image"),
                                                    QDir::currentPath()
                                                        .append(QDir::separator())
                                                        .append("student_outputs")
                                                        .append(QDir::separator())
                                                        .append("final")
                                                        .append(QDir::separator())
                                                        .append(QString::fromStdString(sceneName)), tr("Image Files (*.png)"));
    std::cout << "Saving image to: \"" << filePath.toStdString() << "\"." << std::endl;
    realtime->saveViewportImage(filePath.toStdString());
}

void MainWindow::onValChangeP1(int newValue) {
    p1Slider->setValue(newValue);
    p1Box->setValue(newValue);
    settings.shapeParameter1 = p1Slider->value();
    realtime->settingsChanged();
}

void MainWindow::onValChangeP2(int newValue) {
    p2Slider->setValue(newValue);
    p2Box->setValue(newValue);
    settings.shapeParameter2 = p2Slider->value();
    realtime->settingsChanged();
}

void MainWindow::onValChangeNearSlider(int newValue) {
    //nearSlider->setValue(newValue);
    nearBox->setValue(newValue/100.f);
    settings.nearPlane = nearBox->value();
    realtime->settingsChanged();
}

void MainWindow::onValChangeFarSlider(int newValue) {
    //farSlider->setValue(newValue);
    farBox->setValue(newValue/100.f);
    settings.farPlane = farBox->value();
    realtime->settingsChanged();
}

void MainWindow::onValChangeNearBox(double newValue) {
    nearSlider->setValue(int(newValue*100.f));
    //nearBox->setValue(newValue);
    settings.nearPlane = nearBox->value();
    realtime->settingsChanged();
}

void MainWindow::onValChangeFarBox(double newValue) {
    farSlider->setValue(int(newValue*100.f));
    //farBox->setValue(newValue);
    settings.farPlane = farBox->value();
    realtime->settingsChanged();
}

// sliders update the setting and their box; typing in a box moves its slider
void MainWindow::connectShadows() {
    connect(shadowsBox, &QCheckBox::toggled, this, [this](bool on) {
        settings.shadowsEnabled = on;
        realtime->settingsChanged();
    });

    connect(pcfSlider, &QSlider::valueChanged, this, [this](int v) {
        pcfBox->setValue(v);
        settings.pcfRadius = v;
        realtime->settingsChanged();
    });
    connect(pcfBox, &QSpinBox::valueChanged, pcfSlider, &QSlider::setValue);

    connect(softnessSlider, &QSlider::valueChanged, this, [this](int v) {
        softnessBox->setValue(v / 100.0);
        settings.shadowSoftness = v / 100.f;
        realtime->settingsChanged();
    });
    connect(softnessBox, &QDoubleSpinBox::valueChanged, this, [this](double v) {
        softnessSlider->setValue(int(std::lround(v * 100)));
    });

    connect(mapSizeSlider, &QSlider::valueChanged, this, [this](int v) {
        mapSizeBox->setValue(1 << v);
        settings.shadowMapSize = 1 << v;
        realtime->settingsChanged();
    });

    connect(biasSlider, &QSlider::valueChanged, this, [this](int v) {
        biasBox->setValue(v / 10000.0);
        settings.shadowBias = v / 10000.f;
        realtime->settingsChanged();
    });
    connect(biasBox, &QDoubleSpinBox::valueChanged, this, [this](double v) {
        biasSlider->setValue(int(std::lround(v * 10000)));
    });
}

void MainWindow::connectHdrBloomInstancing() {
    connect(hdrBox, &QCheckBox::toggled, this, [this](bool on) {
        settings.hdr = on;
        realtime->settingsChanged();
    });
    connect(exposureSlider, &QSlider::valueChanged, this, [this](int v) {
        exposureBox->setValue(v / 100.0);               // slider 1..1000 -> 0.01..10
        settings.exposure = v / 100.f;
        realtime->settingsChanged();
    });
    connect(exposureBox, &QDoubleSpinBox::valueChanged, this, [this](double v) {
        exposureSlider->setValue(int(std::lround(v * 100)));
    });
    connect(bloomBox, &QCheckBox::toggled, this, [this](bool on) {
        settings.bloom = on;
        realtime->settingsChanged();
    });

    connect(instancingBox, &QCheckBox::toggled, this, [this](bool on) {
        settings.instancing = on;
        realtime->settingsChanged();
    });
    connect(lanternSlider, &QSlider::valueChanged, this, [this](int v) {
        lanternBox->setValue(v);
        settings.lanternCount = v;
        realtime->settingsChanged();
    });
    connect(lanternBox, &QSpinBox::valueChanged, lanternSlider, &QSlider::setValue);
}

// sarah
void MainWindow::onNormalMappingChanged(bool checked) {
    settings.useNormalMapping = checked;

    if (checked) {
        bumpMapping->setChecked(false);
    }

    realtime->update();
}

void MainWindow::onBumpMappingChanged(bool checked) {
    settings.useBumpMapping = checked;

    if (checked) {
        normalMapping->setChecked(false);
    }

    realtime->update();
}

void MainWindow::onSimpleScrollChanged(bool checked) {
    settings.useSimpleScroll = checked;

    if (checked) {
        complexScroll->setChecked(false);
    }

    realtime->update();
}

void MainWindow::onComplexScrollChanged(bool checked) {
    settings.useComplexScroll = checked;

    if (checked) {
        simpleScroll->setChecked(false);
    }

    realtime->update();
}
