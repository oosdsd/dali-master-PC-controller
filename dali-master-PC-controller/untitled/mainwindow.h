#ifndef MAINWINDOW_H
#define MAINWINDOW_H

#include <QMainWindow>

namespace Ui {
class MainWindow;
}

class QTabWidget;
class QTreeWidget;
class QGroupBox;
class QSplitter;
class QDockWidget;
class QPlainTextEdit;
class QTableWidget;

class MainWindow : public QMainWindow
{
    Q_OBJECT

public:
    explicit MainWindow(QWidget *parent = nullptr);
    ~MainWindow();

private:
    Ui::MainWindow *ui;

    // 三个中心标签页
    QTabWidget     *tabs_;
    QWidget        *gearTab_;
    QWidget        *deviceTab_;
    QWidget        *eventTab_;

    // 停靠窗口：Command Log / Bus Monitor / Query View
    QDockWidget    *dockCmdLog_;
    QPlainTextEdit *cmdLogView_;
    QDockWidget    *dockBusMon_;
    QPlainTextEdit *busMonView_;
    QDockWidget    *dockQuery_;
    QTableWidget   *queryView_;

    // 构建函数
    QWidget*    buildControlGearTab();
    QWidget*    buildControlDeviceTab();
    QWidget*    buildEventControlTab();

    // 各大模块构造
    QSplitter*   makeGearSplitter();
    QTreeWidget* makeGearTree();
    QWidget*     makeGearRightPanel();

    QGroupBox*   makePowerControl();
    QGroupBox*   makeFadeSetting();
    QGroupBox*   makeLevelSetting();
    QGroupBox*   makeDeviceTypeSetting();
    QGroupBox*   makeSceneSetting();

    QSplitter*   makeDeviceSplitter();
    QTreeWidget* makeDeviceTree();
    QWidget*     makeDeviceRightPanel();
    QGroupBox*   makeConfigDeviceLevel();
    QGroupBox*   makeConfigInstanceLevel();
    QGroupBox*   makeInstanceTypeFeature();

    // 菜单 & 停靠区
    void createMenus();
    void createDocks();
    void connectMenus();

    // 串口对话框
    void openSerialDialog();

    // 小工具
    QWidget* wrapInScroll(QWidget *w);
};

#endif // MAINWINDOW_H
