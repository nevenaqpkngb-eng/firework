#ifndef MAINWINDOW_H
#define MAINWINDOW_H

#include <QMainWindow>
#include <QtMqtt/QMqttClient>
#include <QLCDNumber>
#include <QLabel>
#include <QVBoxLayout>
#include <QGridLayout>
#include <QFrame>
#include <QJsonDocument>
#include <QJsonObject>
#include <QSslConfiguration>
#include <QSslSocket>
#include <QRandomGenerator>
#include <QPushButton>
#include <QHBoxLayout>
class MainWindow : public QMainWindow
{
    Q_OBJECT

public:
    MainWindow(QWidget *parent = nullptr);
    ~MainWindow();

private slots:
    void onMqttConnected();
    void onMqttMessageReceived(const QByteArray &message, const QMqttTopicName &topic);
    void onControlButtonClicked(); // 添加这个槽函数声明

private:
    void setupUserInterface();
    QFrame* createSensorCard(QString title, QLCDNumber** lcdPtr, QString unit, QString thresholdDesc);

    QMqttClient *m_client;

    // UI 控件
    QLCDNumber *m_tempLcd;
    QLCDNumber *m_humiLcd;
    QLCDNumber *m_smokeLcd;
    QLCDNumber *m_coLcd;

    QLabel *m_alertBanner;
    QLabel *m_fanLabel;
    QLabel *m_ledLabel;

    // --- 重点：添加这两个变量定义 ---
    QPushButton *m_ctrlBtn;
    bool m_manualAlarm = false;

    const double LIMIT_TEMP = 35.0;
    const int LIMIT_SMOKE = 5000;
    const int LIMIT_CO = 11000;
};
#endif
