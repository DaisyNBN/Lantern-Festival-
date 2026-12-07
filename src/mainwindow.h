#pragma once

#include <QMainWindow>
#include <QCheckBox>
#include <QSlider>
#include <QSpinBox>
#include <QDoubleSpinBox>
#include <QPushButton>
#include "realtime.h"
#include "utils/aspectratiowidget/aspectratiowidget.hpp"

class MainWindow : public QWidget
{
    Q_OBJECT

public:
    void initialize();
    void finish();

private:
    void connectUIElements();
    void connectParam1();
    void connectParam2();
    void connectNear();
    void connectFar();

    // From old Project 6
    // void connectPerPixelFilter();
    // void connectKernelBasedFilter();

    void connectUploadFile();
    void connectSaveImage();
    void connectShadows();
    void connectHdrBloomInstancing();

    // Fog / depth buffer / DoF / camera path (Ke), mainwindow_fogdof.cpp
    void addKeControls(class QVBoxLayout *vLayout);
    void addFogControls(class QVBoxLayout *vLayout);
    void addDofControls(class QVBoxLayout *vLayout);
    void addPathControls(class QVBoxLayout *vLayout);

    Realtime *realtime;
    AspectRatioWidget *aspectRatioWidget;

    // From old Project 6
    // QCheckBox *filter1;
    // QCheckBox *filter2;

    QPushButton *uploadFile;
    QPushButton *saveImage;
    QSlider *p1Slider;
    QSlider *p2Slider;
    QSpinBox *p1Box;
    QSpinBox *p2Box;
    QSlider *nearSlider;
    QSlider *farSlider;
    QDoubleSpinBox *nearBox;
    QDoubleSpinBox *farBox;

    // Shadows
    QCheckBox *shadowsBox;
    QSlider *pcfSlider;
    QSlider *softnessSlider;
    QSlider *mapSizeSlider;
    QSlider *biasSlider;
    QSpinBox *pcfBox;
    QDoubleSpinBox *softnessBox;
    QSpinBox *mapSizeBox;
    QDoubleSpinBox *biasBox;

    // HDR
    QCheckBox *hdrBox;
    QSlider *exposureSlider;
    QDoubleSpinBox *exposureBox;

    //Bloom
    QCheckBox *bloomBox;

    //Instancing
    QCheckBox *instancingBox;
    QSlider *lanternSlider;
    QSpinBox *lanternBox;

    // sarah
    // Normal mapping, bump mapping, scrolling textures
    QCheckBox *normalMapping;
    QCheckBox *bumpMapping;
    QCheckBox *simpleScroll;
    QCheckBox *complexScroll;

private slots:
    // From old Project 6
    // void onPerPixelFilter();
    // void onKernelBasedFilter();

    void onUploadFile();
    void onSaveImage();
    void onValChangeP1(int newValue);
    void onValChangeP2(int newValue);
    void onValChangeNearSlider(int newValue);
    void onValChangeFarSlider(int newValue);
    void onValChangeNearBox(double newValue);
    void onValChangeFarBox(double newValue);

    // sarah
    // Normal mapping, bump mapping, scrolling textures
    void onNormalMappingChanged(bool checked);
    void onBumpMappingChanged(bool checked);
    void onSimpleScrollChanged(bool checked);
    void onComplexScrollChanged(bool checked);
};
