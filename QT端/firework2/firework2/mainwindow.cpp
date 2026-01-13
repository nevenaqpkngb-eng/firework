#include <QNetworkProxy>
#include <QDebug>
#include <QDateTime>
#include "mainwindow.h"
#include <QPushButton>
#include <QHBoxLayout>
#include <QVBoxLayout>
#include <QJsonDocument>
#include <QJsonObject>
MainWindow::MainWindow(QWidget *parent) : QMainWindow(parent)
{
    setupUserInterface();

    // MQTT 配置
    m_client = new QMqttClient(this);
    m_client->setHostname("h62de3fa.ala.cn-hangzhou.emqxsl.cn");
    m_client->setPort(8883);
    m_client->setUsername("417987782");
    m_client->setPassword("zx7823yxd");
    m_client->setClientId("mqtt_control");

    // SSL 通道
    QSslSocket *socket = new QSslSocket(this);
    socket->setPeerVerifyName("h62de3fa.ala.cn-hangzhou.emqxsl.cn");
    QSslConfiguration sslConfig = socket->sslConfiguration();
    sslConfig.setProtocol(QSsl::TlsV1_2);
    sslConfig.setPeerVerifyMode(QSslSocket::VerifyNone);
    sslConfig.setAllowedNextProtocols(QList<QByteArray>() << "mqtt");
    socket->setSslConfiguration(sslConfig);

    connect(socket, &QSslSocket::encrypted, this, [this, socket](){
        m_client->setTransport(socket, QMqttClient::IODevice);
        m_client->connectToHost();
    });

    connect(m_client, &QMqttClient::connected, this, &MainWindow::onMqttConnected);
    connect(m_client, &QMqttClient::messageReceived, this, &MainWindow::onMqttMessageReceived);

    socket->connectToHostEncrypted("h62de3fa.ala.cn-hangzhou.emqxsl.cn", 8883);
}

void MainWindow::setupUserInterface()
{

    this->setWindowTitle("智控防火监控终端 v2.0");
    this->resize(850, 650);
    this->setStyleSheet("QMainWindow { background-color: #0F172A; }"); // 深靛蓝色底

    QWidget *mainWidget = new QWidget(this);
    QVBoxLayout *mainLayout = new QVBoxLayout(mainWidget);
    mainLayout->setSpacing(15);
    mainLayout->setContentsMargins(20, 20, 20, 20);

    // 1. 顶部警报横幅 (动态显示)
    m_alertBanner = new QLabel("正在建立云端安全通道...", this);
    m_alertBanner->setFixedHeight(50);
    m_alertBanner->setAlignment(Qt::AlignCenter);
    m_alertBanner->setStyleSheet(
        "background-color: #334155; color: #94A3B8; border-radius: 8px; "
        "font: bold 18px 'Microsoft YaHei'; border: 1px solid #475569;"
        );
    mainLayout->addWidget(m_alertBanner);

    // 2. 中间传感器数据网格
    QGridLayout *grid = new QGridLayout();
    grid->setSpacing(20);

    grid->addWidget(createSensorCard("环境温度", &m_tempLcd, "°C", "阈值: >35.0"), 0, 0);
    grid->addWidget(createSensorCard("环境湿度", &m_humiLcd, "%", "正常范围: 20-80"), 0, 1);
    grid->addWidget(createSensorCard("烟雾浓度", &m_smokeLcd, "ppm", "警报: >5000"), 1, 0);
    grid->addWidget(createSensorCard("CO 浓度", &m_coLcd, "ppm", "警报: >11000"), 1, 1);

    mainLayout->addLayout(grid);

    // 3. 底部状态栏
    QFrame *statusFrame = new QFrame(this);
    statusFrame->setFixedHeight(80);
    statusFrame->setStyleSheet("background-color: #1E293B; border-radius: 10px; border: 1px solid #334155;");
    QHBoxLayout *statusLayout = new QHBoxLayout(statusFrame);

    m_fanLabel = new QLabel("风扇: --", this);
    m_ledLabel = new QLabel("灯光: --", this);
    QString statusStyle = "color: #CBD5E1; font: 16px 'Microsoft YaHei'; border: none;";
    m_fanLabel->setStyleSheet(statusStyle);
    m_ledLabel->setStyleSheet(statusStyle);

    statusLayout->addWidget(m_fanLabel);
    statusLayout->addStretch();
    statusLayout->addWidget(m_ledLabel);

    mainLayout->addWidget(statusFrame);

    this->setCentralWidget(mainWidget);
    m_ctrlBtn = new QPushButton("远程启动警报", this);
    m_ctrlBtn->setFixedSize(150, 40);
    m_ctrlBtn->setStyleSheet(
        "QPushButton { background-color: #334155; color: white; border-radius: 5px; font: bold 14px; }"
        "QPushButton:hover { background-color: #475569; }"
        "QPushButton:pressed { background-color: #0F172A; }"
        );
    statusLayout->addWidget(m_ctrlBtn);

    connect(m_ctrlBtn, &QPushButton::clicked, this, &MainWindow::onControlButtonClicked);
}
void MainWindow::onControlButtonClicked()
{
    m_manualAlarm = !m_manualAlarm;

    // 发送 JSON 指令给 STM32，Topic 建议单独起一个，比如 "mqtt_control"
    QJsonObject obj;
    obj.insert("cmd", "alarm");
    obj.insert("state", m_manualAlarm ? 1 : 0);

    QJsonDocument doc(obj);
    m_client->publish(QMqttTopicName("mqtt_control"), doc.toJson());

    // 更新按钮样式
    if(m_manualAlarm) {
        m_ctrlBtn->setText("停止警报");
        m_ctrlBtn->setStyleSheet("background-color: #E11D48; color: white; border-radius: 5px; font: bold 14px;");
    } else {
        m_ctrlBtn->setText("远程启动警报");
        m_ctrlBtn->setStyleSheet("background-color: #334155; color: white; border-radius: 5px; font: bold 14px;");
    }
}
// 通用的卡片创建函数
QFrame* MainWindow::createSensorCard(QString title, QLCDNumber** lcdPtr, QString unit, QString thresholdDesc)
{
    QFrame *card = new QFrame(this);
    card->setObjectName("sensorCard");
    card->setStyleSheet(
        "QFrame#sensorCard { background-color: #1E293B; border: 2px solid #334155; border-radius: 15px; }"
        );

    QVBoxLayout *layout = new QVBoxLayout(card);

    QLabel *titleLabel = new QLabel(title);
    titleLabel->setStyleSheet("color: #38BDF8; font: bold 16px; border:none;"); // 天蓝色标题

    *lcdPtr = new QLCDNumber(8);
    (*lcdPtr)->setSegmentStyle(QLCDNumber::Flat);
    (*lcdPtr)->setFixedSize(180, 70);
    (*lcdPtr)->setStyleSheet("color: #2DD4BF; border: none; background: transparent;"); // 霓虹青色数字

    QLabel *infoLabel = new QLabel(thresholdDesc + " " + unit);
    infoLabel->setStyleSheet("color: #64748B; font: 12px; border:none;");

    layout->addWidget(titleLabel, 0, Qt::AlignLeft);
    layout->addWidget(*lcdPtr, 0, Qt::AlignCenter);
    layout->addWidget(infoLabel, 0, Qt::AlignRight);

    return card;
}

void MainWindow::onMqttConnected() { m_client->subscribe(QString("mqtt_001")); }

void MainWindow::onMqttMessageReceived(const QByteArray &message, const QMqttTopicName &topic)
{
    QJsonDocument doc = QJsonDocument::fromJson(message);
    QJsonObject obj = doc.object();

    // 检查是否有状态信息
    if (obj.contains("status")) {
        QString status = obj.value("status").toString();
        if (status == "offline") {
            m_alertBanner->setText("❌ 失去单片机连接 (设备离线)");
            m_alertBanner->setStyleSheet("background-color: #454545; color: #CCCCCC; font: bold 22px;");
            // 将数据清零或设为灰色
            m_tempLcd->display(0);
            return;
        } else if (status == "online") {
            m_alertBanner->setText("✅ 设备已上线，正在接收数据...");
            m_alertBanner->setStyleSheet("background-color: #064E3B; color: #34D399; font: bold 22px;");
            return;
        }
    }
    if (doc.isNull()) return;

    QString data = doc.object().value("data").toString();
    if (data.isEmpty()) return;

    // 1. 数据解析
    double t = 0, h = 0; int s = 0, c = 0;
    QString fan = "关", led = "关";

    QStringList parts = data.split(",");
    for(const QString &p : parts) {
        if(p.contains("温度")) t = p.split("=").last().toDouble();
        else if(p.contains("湿度")) h = p.split("=").last().toDouble();
        else if(p.contains("烟雾")) s = p.split("=").last().toInt();
        else if(p.contains("CO")) c = p.split("=").last().toInt();
        else if(p.contains("风扇")) fan = p.split("=").last();
        else if(p.contains("灯光")) led = p.split("=").last();
    }

    // 2. 更新显示 (数据在此处始终更新)
    m_tempLcd->display(t);
    m_humiLcd->display(h);
    m_smokeLcd->display(s);
    m_coLcd->display(c);
    m_fanLabel->setText("🌀 风扇状态: " + fan);
    m_ledLabel->setText("💡 灯光状态: " + led);

    // 3. 动态判定报警
    QStringList errorMsgs;
    bool isT_Bad = (t >= LIMIT_TEMP);
    bool isS_Bad = (s >= LIMIT_SMOKE);
    bool isC_Bad = (c >= LIMIT_CO);

    // 动态样式刷新逻辑 (自动恢复)
    auto updateCardStyle = [&](QLCDNumber* lcd, bool isBad) {
        if(isBad) lcd->parentWidget()->setStyleSheet("QFrame#sensorCard { background-color: #450A0A; border: 2px solid #EF4444; border-radius: 15px; }"); // 红色警报背景
        else lcd->parentWidget()->setStyleSheet("QFrame#sensorCard { background-color: #1E293B; border: 2px solid #334155; border-radius: 15px; }"); // 恢复正常背景
    };

    updateCardStyle(m_tempLcd, isT_Bad);
    updateCardStyle(m_smokeLcd, isS_Bad);
    updateCardStyle(m_coLcd, isC_Bad);

    if(isT_Bad) errorMsgs << "【高温】";
    if(isS_Bad) errorMsgs << "【烟雾浓度过高】";
    if(isC_Bad) errorMsgs << "【一氧化碳超标】";

    // 4. 更新横幅状态 (代替弹窗，解决卡死)
    if(!errorMsgs.isEmpty()) {
        m_alertBanner->setText("⚠️ 警报: " + errorMsgs.join(" ") + " 请立即处理!");
        m_alertBanner->setStyleSheet("background-color: #B91C1C; color: white; border-radius: 8px; font: bold 20px 'Microsoft YaHei';");
    } else {
        m_alertBanner->setText("✅ 系统运行正常 - 监控中");
        m_alertBanner->setStyleSheet("background-color: #064E3B; color: #34D399; border-radius: 8px; font: bold 18px 'Microsoft YaHei'; border: 1px solid #065F46;");
    }
    if(!errorMsgs.isEmpty()) {
        m_alertBanner->setText("⚠️ 警报: " + errorMsgs.join(" ") + "!");
        m_alertBanner->setStyleSheet("background-color: #B91C1C; color: white; border-radius: 8px; font: bold 20px;");
    } else {
        // 【关键修复】如果没有报警，且代码运行到这里说明收到了数据，必须显示正常
        m_alertBanner->setText("✅ 系统运行正常 - 监控中");
        m_alertBanner->setStyleSheet("background-color: #064E3B; color: #34D399; border-radius: 8px; font: bold 18px;");
    }
}

MainWindow::~MainWindow() {}
