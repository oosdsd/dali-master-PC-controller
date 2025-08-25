#include "mainwindow.h"
#include "ui_mainwindow.h"

#include <QMenuBar>
#include <QMenu>
#include <QAction>
#include <QTabWidget>
#include <QSplitter>
#include <QTreeWidget>
#include <QTreeWidgetItem>
#include <QGroupBox>
#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QGridLayout>
#include <QLabel>
#include <QPushButton>
#include <QComboBox>
#include <QSpinBox>
#include <QScrollArea>
#include <QDockWidget>
#include <QPlainTextEdit>
#include <QTableWidget>
#include <QHeaderView>
#include <QDialog>
#include <QFormLayout>
#include <QDialogButtonBox>
#include <QLineEdit>
#include <QRadioButton>
#include <QMessageBox>
#include <QDebug>

MainWindow::MainWindow(QWidget *parent)
    : QMainWindow(parent),
      ui(new Ui::MainWindow)
{
    ui->setupUi(this);
    setWindowTitle("DALI Master Controller (Not Connect.)");

    // 中心部件：三个 Tab
    tabs_ = new QTabWidget(this);
    gearTab_   = buildControlGearTab();
    deviceTab_ = buildControlDeviceTab();
    eventTab_  = buildEventControlTab();
    tabs_->addTab(gearTab_,   "Control Gear");
    tabs_->addTab(deviceTab_, "Control Device");
    tabs_->addTab(eventTab_,  "Event Control");
    setCentralWidget(tabs_);

    // 菜单 & 停靠面板
    createMenus();
    createDocks();
    connectMenus();

    resize(1200, 800);
}

MainWindow::~MainWindow()
{
    delete ui;
}

/*-----------------------------------------------
   菜单 和 停靠面板
  ----------------------------------------------*/

void MainWindow::createMenus()
{
    // File
    auto mFile = menuBar()->addMenu("File");
    mFile->addAction("Exit", this, &QMainWindow::close);

    // Command
    auto mCmd = menuBar()->addMenu("Command");
    mCmd->addAction("Manual Command ...");
    mCmd->addAction("Send Code ...");
    mCmd->addSeparator();
    mCmd->addAction("Reacquire");
    mCmd->addSeparator();
    mCmd->addAction("Random Address Allocation ...");
    mCmd->addAction("Direct Address Allocation ...");

    // View
    auto mView = menuBar()->addMenu("View");
    mView->addAction("Command Log")->setCheckable(true);
    mView->addAction("Bus Monitor View")->setCheckable(true);
    mView->addAction("Query View")->setCheckable(true);

    // Settings
    auto mSet = menuBar()->addMenu("Settings");
    mSet->addAction("Serial ...");
    mSet->addAction("Connect");
    mSet->addAction("Disconnect");

    // Help
    auto mHelp = menuBar()->addMenu("Help");
    mHelp->addAction("Version ...");
}

void MainWindow::createDocks()
{
    // Command Log
    dockCmdLog_  = new QDockWidget("Command Log", this);
    cmdLogView_  = new QPlainTextEdit(dockCmdLog_);
    cmdLogView_->setReadOnly(true);
    dockCmdLog_->setWidget(cmdLogView_);
    addDockWidget(Qt::BottomDockWidgetArea, dockCmdLog_);
    dockCmdLog_->hide();

    // Bus Monitor View
    dockBusMon_  = new QDockWidget("Bus Monitor View", this);
    busMonView_  = new QPlainTextEdit(dockBusMon_);
    busMonView_->setReadOnly(true);
    dockBusMon_->setWidget(busMonView_);
    addDockWidget(Qt::BottomDockWidgetArea, dockBusMon_);
    dockBusMon_->hide();

    // Query View
    dockQuery_   = new QDockWidget("Query View", this);
    queryView_   = new QTableWidget(0, 2, dockQuery_);
    queryView_->setHorizontalHeaderLabels({ "Variable", "Value" });
    queryView_->horizontalHeader()->setStretchLastSection(true);
    dockQuery_->setWidget(queryView_);
    addDockWidget(Qt::RightDockWidgetArea, dockQuery_);
    dockQuery_->hide();
}

void MainWindow::connectMenus()
{
    // View 菜单切换停靠
    auto view = menuBar()->actions().at(2)->menu();
    auto acts = view->actions();
    connect(acts[0], &QAction::toggled, dockCmdLog_, &QDockWidget::setVisible);
    connect(dockCmdLog_, &QDockWidget::visibilityChanged, acts[0], &QAction::setChecked);
    connect(acts[1], &QAction::toggled, dockBusMon_, &QDockWidget::setVisible);
    connect(dockBusMon_, &QDockWidget::visibilityChanged, acts[1], &QAction::setChecked);
    connect(acts[2], &QAction::toggled, dockQuery_, &QDockWidget::setVisible);
    connect(dockQuery_, &QDockWidget::visibilityChanged, acts[2], &QAction::setChecked);

    // Settings -> Serial ...
    auto settings = menuBar()->actions().at(3)->menu();
    connect(settings->actions().first(), &QAction::triggered,
            this, &MainWindow::openSerialDialog);
}

void MainWindow::openSerialDialog()
{
    QDialog dlg(this);
    dlg.setWindowTitle("Serial");
    auto form = new QFormLayout(&dlg);
    auto cbPort = new QComboBox(&dlg);
    auto cbBaud = new QComboBox(&dlg);
    cbPort->addItems({ "COM1","COM2","COM3","COM4" });
    cbBaud->addItems({ "auto","115200","250000" });
    cbBaud->setCurrentText("auto");
    form->addRow("Port:", cbPort);
    form->addRow("Baud rate:", cbBaud);

    auto btns = new QDialogButtonBox(QDialogButtonBox::Ok|QDialogButtonBox::Cancel, &dlg);
    form->addWidget(btns);
    connect(btns, &QDialogButtonBox::accepted, &dlg, &QDialog::accept);
    connect(btns, &QDialogButtonBox::rejected, &dlg, &QDialog::reject);
    dlg.exec();
}

/*-----------------------------------------------
   Control Gear Tab
  ----------------------------------------------*/

QWidget* MainWindow::buildControlGearTab()
{
    auto container = new QWidget(this);
    auto vlay = new QVBoxLayout(container);
    // 左右拆分
    vlay->addWidget(makeGearSplitter());
    return container;
}

QSplitter* MainWindow::makeGearSplitter()
{
    auto sp = new QSplitter(Qt::Horizontal);
    sp->addWidget(makeGearTree());
    sp->addWidget(wrapInScroll(makeGearRightPanel()));
    sp->setStretchFactor(0, 0);
    sp->setStretchFactor(1, 1);
    return sp;
}

// 右侧菜单栏
QTreeWidget* MainWindow::makeGearTree()
{
    auto tree = new QTreeWidget;
    tree->setHeaderHidden(true);
    tree->setMinimumWidth(260);
    auto root  = new QTreeWidgetItem(tree, { "ROOT" });
    new QTreeWidgetItem(root, { "Broadcast" });
    auto g1     = new QTreeWidgetItem(root, { "Group 1" });
    auto na     = new QTreeWidgetItem(root, { "Not Assigned" });
    new QTreeWidgetItem(g1, { "Address 1" });
    new QTreeWidgetItem(na, { "Address 0" });
    new QTreeWidgetItem(na, { "Address 2" });
    tree->expandAll();
    return tree;
}

QWidget* MainWindow::makeGearRightPanel()
{
    auto w = new QWidget;
    auto v = new QVBoxLayout(w);
    v->addWidget(makePowerControl());
    v->addWidget(makeFadeSetting());
    v->addWidget(makeLevelSetting());
    v->addWidget(makeDeviceTypeSetting());
    v->addWidget(makeSceneSetting());
    v->addStretch();
    return w;
}

QGroupBox* MainWindow::makePowerControl()
{
    auto box = new QGroupBox("Power Control");
    auto v   = new QVBoxLayout(box);

    // 第一行按钮
    auto h1 = new QHBoxLayout;
    QStringList labels = {"Max", "Off", "Up", "Step up", "Down", "Step down", "Min"};

    for (const QString &txt : labels) {
        QPushButton *btn = new QPushButton(txt);
        h1->addWidget(btn);
        connect(btn, &QPushButton::clicked, this, [=]() {
            handleButton(txt);
        });
    }
    h1->addStretch();

    // 第二行 Direct + GoToScene
    QSlider *slider = new QSlider(Qt::Horizontal);
    slider->setRange(0, 255);
    slider->setTickInterval(25);
    slider->setTickPosition(QSlider::TicksBelow);
    slider->setSingleStep(1);
    QLabel *label = new QLabel("ActualLevel");
    QLineEdit *valueDisplay = new QLineEdit("0");
    valueDisplay->setFixedWidth(40);
    valueDisplay->setReadOnly(true);

    connect(slider, &QSlider::valueChanged, valueDisplay, [=](int value){
        valueDisplay->setText(QString::number(value));
    });


    auto h2 = new QHBoxLayout;
    h2->addWidget(label);
    auto sp = new QSpinBox; sp->setRange(0,255); sp->setValue(0);
    h2->addWidget(slider);
    h2->addWidget(new QPushButton("Direct"));
    h2->addSpacing(24);
    h2->addWidget(new QLabel("Go to SCENE:"));
    auto cb = new QComboBox; for (int i=0;i<16;++i) cb->addItem(QString::number(i));
    h2->addWidget(cb);
    h2->addWidget(new QPushButton("Go to SCENE"));
    h2->addStretch();

    v->addLayout(h1);
    v->addLayout(h2);
    return box;
}

QGroupBox* MainWindow::makeFadeSetting()
{
    auto box = new QGroupBox("Fade Setting");
    auto g   = new QGridLayout(box);

    // Fade time
    g->addWidget(new QLabel("Fade time:"),0,0);
    auto ft = new QComboBox; ft->addItems({
        "0 (no fade)","1 (0.707sec)","2 (1.0sec)","3 (1.4sec)",
        "4 (2.0sec)","5 (2.8sec)","6 (4.0sec)","7 (5.7sec)",
        "8 (8.0sec)","9 (11.3sec)","10 (16.0sec)","11 (22.6sec)",
        "12 (32.0sec)","13 (45.3sec)","14 (64.0sec)","15 (90.5sec)"});
    g->addWidget(ft, 0,1);
    auto fadetime_button = new QPushButton("set");
    g->addWidget(fadetime_button, 0,2);
    connect(fadetime_button, &QPushButton::clicked, this, &MainWindow::onFadeSetClicked);

    // Fade rate
    g->addWidget(new QLabel("Fade rate:"),1,0);
    auto fr = new QComboBox; fr->addItems({
        "1 (358steps/sec)","2 (253steps/sec)","3 (179steps/sec)",
        "4 (127steps/sec)","5 (89.4steps/sec)","6 (63.3steps/sec)",
        "7 (44.7steps/sec)","8 (31.6steps/sec)","9 (22.4steps/sec)",
        "10 (15.8steps/sec)","11 (11.2steps/sec)","12 (7.9steps/sec)",
        "13 (5.6steps/sec)","14 (4.0steps/sec)","15 (2.8steps/sec)"});
    g->addWidget(fr,1,1);
    auto faderate_button = new QPushButton("set");
    g->addWidget(faderate_button,1,2);
    connect(faderate_button, &QPushButton::clicked, this, &MainWindow::onRateSetClicked);

    // Extended Fade time、

    //拓张渐变基数
    g->addWidget(new QLabel("Extended Fade time [Base]:"),2,0);
    auto eb = new QComboBox;
    for(int i=1;i<=16;++i) eb->addItem(QString::number(i));
    g->addWidget(eb,2,1);
    auto fade_base_button = new QPushButton("set");
    g->addWidget(fade_base_button,2,2);
    connect(fade_base_button, &QPushButton::clicked, this, &MainWindow::onExtBaseSetClicked);

    //拓展渐变时长
    g->addWidget(new QLabel("Extended Fade time [Mul]:"),3,0);
    auto em = new QComboBox; em->addItems({"0","100ms","1s","10s","1min"});
    g->addWidget(em,3,1);
    auto fade_mul_button = new QPushButton("set");
    g->addWidget(fade_mul_button,3,2);
    connect(fade_mul_button, &QPushButton::clicked, this, &MainWindow::onExtMulSetClicked);

    return box;
}

QGroupBox* MainWindow::makeLevelSetting()
{

    auto box = new QGroupBox("Level Setting");
    auto g   = new QGridLayout(box);

    g->addWidget(new QLabel("Maximum Level:"),0,0);
    QLabel* valueLabel = new QLabel("0"); // 初始值为0

    //hLayout->addSpacing(2);

    //g->addWidget(valueLabel,0,3);

    valueLabel->setContentsMargins(5, 0, 5, 0);       // 左右留5像素

    QSlider *slider = new QSlider(Qt::Horizontal);
    slider->setRange(0, 255);
    slider->setTickInterval(25);
    slider->setTickPosition(QSlider::TicksBelow);
    slider->setSingleStep(1);
    slider->setFixedWidth(300); // 控制滑块长度
    //g->addWidget(slider,0,4); // 左对齐

    auto hLayout = new QHBoxLayout;
    hLayout->addWidget(valueLabel);
    hLayout->addItem(new QSpacerItem(1, 0, QSizePolicy::Fixed, QSizePolicy::Minimum));
    hLayout->addWidget(slider);

    g->addLayout(hLayout, 0, 1, 1, 3); // 占据第0行第1~3列

//    auto Maxleve_set = new QPushButton("set");
//    Maxleve_set->setFixedWidth(60); // 控制按钮宽度
//    hLayout->addWidget(Maxleve_set); // 左对齐

    g->setColumnStretch(1, 0);
    g->setColumnStretch(2, 0);

#if 0
    auto box = new QGroupBox("Level Setting");
    auto g   = new QGridLayout(box);

    g->addWidget(new QLabel("Store to:"),0,0);
    auto st = new QComboBox; st->addItems({
        "Maximum Level","Minimum Level",
        "Power-On Level","System-Failure Level"});
    g->addWidget(st,0,1);

    g->addWidget(new QLabel("Use Actual"),1,0);
    g->addWidget(new QRadioButton,1,1);
    g->addWidget(new QLabel("Direct:"),2,0);
    auto dr = new QSpinBox; dr->setRange(0,255);
    g->addWidget(dr,2,1);
    g->addWidget(new QPushButton("Set"),2,2);
#endif
    return box;
}

QGroupBox* MainWindow::makeDeviceTypeSetting()
{
    auto box = new QGroupBox("Device Type Setting");
    auto lay = new QHBoxLayout(box);
    lay->addWidget(new QPushButton("DT6 (207)"));
    lay->addWidget(new QPushButton("DT8 (209)"));
    lay->addStretch();
    return box;
}

QGroupBox* MainWindow::makeSceneSetting()
{
    auto box = new QGroupBox("Scene Setting");
    auto v   = new QVBoxLayout(box);

    // 16 track + spin
    for(int i=0;i<16;++i){
        auto row = new QHBoxLayout;
        row->addWidget(new QLabel(QString("Scene %1:").arg(i)));
        auto sp = new QSpinBox; sp->setRange(0,255);
        sp->setValue(255);
        row->addWidget(sp);
        v->addLayout(row);
    }
    auto h = new QHBoxLayout;
    h->addWidget(new QPushButton("Save"));
    h->addWidget(new QPushButton("Load"));
    h->addWidget(new QPushButton("Set"));
    v->addLayout(h);
    return box;
}

/*-----------------------------------------------
   Control Device Tab
  ----------------------------------------------*/

QWidget* MainWindow::buildControlDeviceTab()
{
    auto c = new QWidget;
    auto v = new QVBoxLayout(c);
    v->addWidget(new QLabel("DALI Master Ver.2.1    - Broadcast"));
    v->addWidget(makeDeviceSplitter());
    return c;
}

QSplitter* MainWindow::makeDeviceSplitter()
{
    auto sp = new QSplitter(Qt::Horizontal);
    sp->addWidget(makeDeviceTree());
    sp->addWidget(wrapInScroll(makeDeviceRightPanel()));
    sp->setStretchFactor(0,0);
    sp->setStretchFactor(1,1);
    return sp;
}

QTreeWidget* MainWindow::makeDeviceTree()
{
    auto tree = new QTreeWidget;
    tree->setHeaderHidden(true);
    tree->setMinimumWidth(260);
    auto root = new QTreeWidgetItem(tree, { "ROOT" });
    new QTreeWidgetItem(root, { "Broadcast" });
    auto dg = new QTreeWidgetItem(root, { "Device Groups" });
    auto ig = new QTreeWidgetItem(root, { "Instance Groups" });
    tree->expandAll();
    return tree;
}

QWidget* MainWindow::makeDeviceRightPanel()
{
    auto w = new QWidget;
    auto v = new QVBoxLayout(w);
    v->addWidget(makeConfigDeviceLevel());
    v->addWidget(makeConfigInstanceLevel());
    v->addWidget(makeInstanceTypeFeature());
    v->addStretch();
    return w;
}

QGroupBox* MainWindow::makeConfigDeviceLevel()
{
    auto box = new QGroupBox("Configuration (Device Level)");
    auto g   = new QGridLayout(box);
    g->addWidget(new QLabel("App Controller:"),0,0);
    g->addWidget(new QPushButton("Enable"),0,1);
    g->addWidget(new QPushButton("Disable"),0,2);
    g->addWidget(new QLabel("Power Cycle Notif:"),1,0);
    g->addWidget(new QPushButton("Enable"),1,1);
    g->addWidget(new QPushButton("Disable"),1,2);
    g->addWidget(new QLabel("Event Priority:"),2,0);
    auto cb = new QComboBox; cb->addItems({"2","3","4","5"});
    g->addWidget(cb,2,1);
    g->addWidget(new QPushButton("Set"),2,2);
    return box;
}

QGroupBox* MainWindow::makeConfigInstanceLevel()
{
    auto box = new QGroupBox("Configuration (Instance Level)");
    auto g   = new QGridLayout(box);

    auto btn_enable = new QPushButton("Enable");

    g->addWidget(new QLabel("Instance:"),0,0);
    g->addWidget(btn_enable,0,1);
    g->addWidget(new QPushButton("Disable"),0,2);
    g->addWidget(new QLabel("Instance Group:"),1,0);
    auto cb = new QComboBox; cb->addItems({"Primary","1","2"});
    g->addWidget(cb,1,1);
    g->addWidget(new QPushButton("Set"),1,2);
    g->addWidget(new QLabel("Event Priority:"),2,0);
    auto cb2 = new QComboBox; cb2->addItems({"2","3","4","5"});
    g->addWidget(cb2,2,1);
    g->addWidget(new QPushButton("Set"),2,2);
    g->addWidget(new QLabel("Event Scheme:"),3,0);
    auto cb3 = new QComboBox; cb3->addItems({"0","1","2","3","4"});
    g->addWidget(cb3,3,1);
    g->addWidget(new QPushButton("Set"),3,2);

    connect(btn_enable, &QPushButton::clicked, this, &MainWindow::onDisableClicked);

    return box;
}

QGroupBox* MainWindow::makeInstanceTypeFeature()
{
    auto box = new QGroupBox("Instance Type / Feature Type");
    auto h   = new QHBoxLayout(box);
    h->addWidget(new QLabel("— not supported in this demo —"));
    return box;
}

/*-----------------------------------------------
   Event Control Tab
  ----------------------------------------------*/

QWidget* MainWindow::buildEventControlTab()
{
    auto box = new QWidget;
    auto v   = new QVBoxLayout(box);
    v->addWidget(new QLabel("Event Control (register 16-bit frame)"));
    // 简化为纯文本显示
    v->addWidget(new QLabel("Receive Event:"));
    v->addWidget(new QLineEdit);
    v->addWidget(new QLabel("Send Frame:"));
    v->addWidget(new QLineEdit);
    v->addWidget(new QPushButton("Enable"));
    return box;
}

/*-----------------------------------------------
   工具函数：包装滚动区
  ----------------------------------------------*/

QWidget* MainWindow::wrapInScroll(QWidget *w)
{
    auto sa = new QScrollArea;
    sa->setWidgetResizable(true);
    sa->setWidget(w);
    return sa;
}


void MainWindow::onDisableClicked()
{
    // 这里写你要处理的逻辑
    // 比如弹窗
    QMessageBox::information(this, "提示", "Fade Rate Set 按下了！");
}

// 所有按钮槽函数空实现
void MainWindow::onPowerButtonClicked(int idx) {


}

void MainWindow::handleButton(const QString &label) {
    if (label == "Max") {

    } else if (label == "Off") {
        // 关闭灯光
    } //
}

void MainWindow::onPowerDirectClicked() {}
void MainWindow::onPowerGoSceneClicked() {}
void MainWindow::onFadeSetClicked() {}
void MainWindow::onRateSetClicked() {}
void MainWindow::onExtBaseSetClicked() {}
void MainWindow::onExtMulSetClicked() {}
void MainWindow::onLevelSetClicked() {}
void MainWindow::onDT6Clicked() {}
void MainWindow::onDT8Clicked() {}
void MainWindow::onSceneSaveClicked() {}
void MainWindow::onSceneLoadClicked() {}
void MainWindow::onSceneSetClicked() {}
void MainWindow::onDevEnableClicked() {}
void MainWindow::onDevDisableClicked() {}
void MainWindow::onPowerEnableClicked() {}
void MainWindow::onPowerDisableClicked() {}
void MainWindow::onDevSetClicked() {}
void MainWindow::onInstEnableClicked() {}
void MainWindow::onInstDisableClicked() {}
void MainWindow::onInstGroupSetClicked() {}
void MainWindow::onInstPrioritySetClicked() {}
void MainWindow::onInstSchemeSetClicked() {}
void MainWindow::onEventEnableClicked() {}
