#include "server.h"
#include "ui_server.h"
//注意m_webSocketServer是自定义的websocketserver类型，QtWebSockets/QWebSocketServer
Server::Server(QWidget *parent)
    : QMainWindow(parent)
    , ui(new Ui::Server)
    , m_webSocketServer(new WebSocketServer(this))
    , m_isServerRunning(false)
{
    ui->setupUi(this);

    // 创建指示灯（自定义LedIndicator控件，用于显示服务器连接状态）
    m_connectionStatus = new LedIndicator(this);
    // 添加到布局中（将指示灯加入窗口布局）
    layout()->addWidget(m_connectionStatus);

    // 将指示灯设置为覆盖模式
    m_connectionStatus->setParent(this);//明确指示灯的父对象为当前窗口，确保销毁时自动释放
    m_connectionStatus->move(width() - m_connectionStatus->width() - 10,
                             height() - m_connectionStatus->height() - 5);//手动定位指示灯到窗口右下角（距边缘10/5像素）
    //固定窗口大小为522x342像素，防止用户调整
    this -> setFixedSize(QSize(522, 342));

    // 加载CSS样式
    QFile file(":/resources/windows.css");//从资源文件中读取CSS样式表
    if (file.open(QIODevice::ReadOnly)) {//以只读方式打开文件
        QString strCss = file.readAll();//读取全部CSS内容
        this->setStyleSheet(strCss);//应用CSS到当前窗口及子控件
        file.close();//关闭文件，释放资源
    } else {
        qDebug() << "无法加载CSS文件";
    }//打开失败时输出调试信息

    // 设置初始IP地址
    ui->ip_text->setText(getLocalIp());
    ui->port_box->setValue(8080);

    // 连接WebSocketServer。
    setupConnections();

    // 加载上次的设置
    QSettings settings;//实例化QSettings，默认使用系统注册表
    ui->ip_text->setText(settings.value("Server/ip", getLocalIp()).toString());//读取上次保存的IP，默认用本机IP
    ui->port_box->setValue(settings.value("Server/port", "8080").toInt());//读取上次保存的端口，默认8080

    // 初始化状态,更新服务器的状态
    updateServerStatus(false);


    // 定时的更新当前和服务端连接客户端数量,不断更新目前与服务器进行连接的客户端数量
    m_timer = new QTimer(this);
    m_timer ->setInterval(5000);// 5秒自动检查一次
    connect(m_timer, &QTimer::timeout, this, &Server::diplayClientCounts);//绑定定时器超时信号到显示客户端数量的槽函数
    m_timer -> start();// 启动定时器
}

Server::~Server()
{
    // 保存设置
    QSettings settings;
    settings.setValue("Server/ip", ui->ip_text->toPlainText().trimmed());
    settings.setValue("Server/port", ui->port_box->text());
    //如果服务器正在运行
    if (m_isServerRunning) {
        m_webSocketServer->stopServer();//调用WebSocketServer的stopServer()停止服务
    }
    delete ui;//释放UI对象
}

void Server::diplayClientCounts(){
    // 更新连接数的显示
    int clientCount = m_webSocketServer->getClientCount();//从WebSocketServer获取当前客户端数量
    ui->status_label->setText(QString("服务器状态: 运行中 (%1 个客户端连接)").arg(clientCount));
}

QString Server::getLocalIp()
{
    QString hostName = QHostInfo::localHostName();

    QStringList availableIps;
    QString preferredIp;

    // 获取所有网络接口.这会返回一个QList<QNetworkInterface>，包含本机所有网卡（物理或虚拟）的信息。
    QList<QNetworkInterface> interfaces = QNetworkInterface::allInterfaces();

    //foreach,遍历容器元素的循环语句，与下面代码等价：
    /*  for (int i = 0; i < interfaces.size(); ++i)
        {
        const QNetworkInterface &interfac = interfaces[i];
        }
     */
    foreach (const QNetworkInterface &interfac, interfaces) {
        // 跳过回环接口（如127.0.0.1对应的接口）、未启用或未运行的接口
        if (interfac.flags().testFlag(QNetworkInterface::IsLoopBack) ||
            !interfac.flags().testFlag(QNetworkInterface::IsUp) ||
            !interfac.flags().testFlag(QNetworkInterface::IsRunning)) {
            continue;
        }

        // ui->chat_frame->appendPlainText("📡 网络接口: " + interface.humanReadableName());-测试用代码，可忽略：

        // 获取该接口的所有IP地址
        QList<QNetworkAddressEntry> entries = interfac.addressEntries();
        foreach (const QNetworkAddressEntry &entry, entries) {
            QHostAddress ip = entry.ip();
            // 判断当前IP协议是否为IPv4
            if (ip.protocol() == QAbstractSocket::IPv4Protocol) {
                QString ipStr = ip.toString();
                availableIps.append(ipStr);

                QString displayText;
                if (ip.isLoopback()) {
                    displayText = "➰ 回环: " + ipStr;
                } else if (ip.isInSubnet(QHostAddress("192.168.0.0"), 16)) {
                    displayText = "🏠 局域网: " + ipStr;
                    if (preferredIp.isEmpty()) preferredIp = ipStr;
                } else if (ip.isInSubnet(QHostAddress("10.0.0.0"), 8)) {
                    displayText = "🏠 局域网: " + ipStr;
                    if (preferredIp.isEmpty()) preferredIp = ipStr;
                } else if (ip.isInSubnet(QHostAddress("172.16.0.0"), 12)) {
                    displayText = "🏠 局域网: " + ipStr;
                    if (preferredIp.isEmpty()) preferredIp = ipStr;
                } else if (ip.isInSubnet(QHostAddress("169.254.0.0"), 16)) {
                    displayText = "🔗 链路本地: " + ipStr;
                } else {
                    displayText = "🌍 公网: " + ipStr;
                    if (preferredIp.isEmpty()) preferredIp = ipStr;
                }

                // 显示子网掩码
                displayText += " / " + entry.netmask().toString();
                ui->chat_frame->appendPlainText("   " + displayText);
            }
        }
        ui->chat_frame->appendPlainText("");
    }

    if (availableIps.isEmpty()) {
        ui->chat_frame->appendPlainText("❌ 未找到可用IPv4地址");
        ui->chat_frame->appendPlainText("💡 使用回环地址: 127.0.0.1");
        return "127.0.0.1";
    }

    return preferredIp;
}

// 辅助函数：获取连接状态字符串
QString Server::getSocketStateString(QAbstractSocket::SocketState state)
{
    //1. 将QAbstractSocket的状态枚举转换为易读的字符串（带 emoji 标识），用于 UI 显示。
    switch (state) {
    case QAbstractSocket::UnconnectedState: return "❌ 未连接";
    case QAbstractSocket::HostLookupState: return "🔍 正在查找主机...";
    case QAbstractSocket::ConnectingState: return "🔄 正在连接...";
    case QAbstractSocket::ConnectedState: return "✅ 已连接";
    case QAbstractSocket::ClosingState: return "⏹️ 正在关闭...";
    default: return "❓ 未知状态";
    }
}

//设置信号与槽连接:把需要连接的信号槽封装成了一个函数统一进行连接。
void Server::setupConnections()
{
    connect(m_webSocketServer, &WebSocketServer::serverStarted, this, &Server::onServerStarted);
    /*
    如果serverStarted信号被发出了，说明 WebSocket 服务器启动成功并开始监听端口,
    那么Server对象会执行onServerStarted槽函数处理这个事件：更新服务器运行状态标记为 “运行中”，
    将状态指示灯设为闪烁黄色，记录服务器启动日志，并更新 UI 上的按钮状态（禁用 “监听” 按钮、启用 “关闭” 按钮）。
    */
    connect(m_webSocketServer, &WebSocketServer::serverStopped, this, &Server::onServerStopped);
    /*
    如果serverStopped信号被发出了，说明 WebSocket 服务器已停止监听端口，
    那么Server对象会执行onServerStopped槽函数处理这个事件：更新服务器运行状态标记为 “未运行”，将状态指示灯设为闪烁红色，
    记录服务器停止日志，并更新 UI 上的按钮状态（启用 “监听” 按钮、禁用 “关闭” 按钮）。
    */
    connect(m_webSocketServer, &WebSocketServer::clientConnected, this, &Server::onClientConnected);
    /*
     如果clientConnected信号被发出了，说明有新的客户端成功连接到服务器，
     那么Server对象会执行onClientConnected槽函数处理这个事件：将状态指示灯设为闪烁绿色（表示有活跃连接），
     记录客户端连接的日志（包含客户端 ID 和连接时间），并在 UI 日志区域提示 “有新的客户端连接”。
    */
    connect(m_webSocketServer, &WebSocketServer::clientDisconnected, this, &Server::onClientDisconnected);
    /*
     如果clientDisconnected信号被发出了，说明有客户端与服务器断开了连接，
     那么Server对象会执行onClientDisconnected槽函数处理这个事件：若此时已无客户端连接，
     将状态指示灯设为闪烁红色，记录客户端断开的日志（包含客户端 ID 和断开时间）。
    */
    connect(m_webSocketServer, &WebSocketServer::errorOccurred, this, &Server::onErrorOccurred);
    /*
     如果errorOccurred信号被发出了，说明服务器在运行过程中发生了错误（如监听失败、连接异常等），
     那么Server对象会执行onErrorOccurred槽函数处理这个事件：
     将错误信息（包含错误内容和发生时间）记录到 UI 日志区域，便于开发者排查问题。
     */
    connect(m_webSocketServer, &WebSocketServer::messageReceived, this, &Server::onMessageReceived);
    /*
     如果messageReceived信号被发出了，说明服务器收到了客户端发送的消息，
     那么Server对象会执行onMessageReceived槽函数处理这个事件：
     记录消息的基本信息（包含消息类型、发送者 ID 和接收时间）到 UI 日志区域，用于监控客户端与服务器的消息交互。
    */
}

//开启监听按钮
void Server::on_listen_btn_clicked()
{
    QString ip = ui->ip_text->toPlainText().trimmed();
    QString portText = ui->port_box->text().trimmed();

    if (ip.isEmpty()) {
        QMessageBox::warning(this, "输入错误", "请输入有效的IP地址");
        ui->ip_text->setFocus();
        return;
    }

    if (portText.isEmpty()) {
        QMessageBox::warning(this, "输入错误", "请输入端口号");
        ui->port_box->setFocus();
        return;
    }

    quint16 port = portText.toUShort();
    if (port == 0) {
        QMessageBox::warning(this, "输入错误", "请输入有效的端口号 (1-65535)");
        ui->port_box->setFocus();
        return;
    }

    // 启动WebSocket服务器,成功输出日志信息，失败则返回。实际的监听在websocketserver::startServer函数中进行
    if (m_webSocketServer->startServer(ip, port)) {
        //第一次出现appendLog，实际上是一个自定义的日志输出函数。
        appendLog(QString("[%1] 服务器启动成功，监听端口: %2")
                      .arg(QDateTime::currentDateTime().toString("yyyy-MM-dd HH:mm:ss"))
                      .arg(port));
    } else {
        appendLog(QString("[%1] ❌ 服务器启动失败")
                      .arg(QDateTime::currentDateTime().toString("yyyy-MM-dd HH:mm:ss")));
    }
}
//关闭连接按钮，点击后关闭m_webSocketServer，并且输出日志。
void Server::on_close_btn_clicked()
{
    if (m_isServerRunning) {
        m_webSocketServer->stopServer();
        appendLog(QString("[%1] 服务器已停止")
                      .arg(QDateTime::currentDateTime().toString("yyyy-MM-dd HH:mm:ss")));
    }
}

//每次点击按钮都会显示一个本机的ip并且通过日志输出。
void Server::on_search_btn_clicked()
{
    // 搜索并显示本机IP地址
    QString localIp = getLocalIp(); //调用getLocalIp()获取本机IP
    ui->ip_text->setText(localIp);
    appendLog(QString("[%1] 检测到本机IP: %2")
                  .arg(QDateTime::currentDateTime().toString("yyyy-MM-dd HH:mm:ss"))
                  .arg(localIp));
}
//程序退出按钮：
void Server::on_exit_btn_clicked()
{
    //如果服务器正在运行，那么弹出对话框询问是否关闭。
    if (m_isServerRunning) {
        QMessageBox::StandardButton reply = QMessageBox::question(
            this, "确认退出",
            "服务器正在运行，确定要退出吗？",
            QMessageBox::Yes | QMessageBox::No
            );
    //如果是否，就返回，无需关闭
        if (reply == QMessageBox::No) {
            return;
        }
        m_webSocketServer->stopServer();
    }
    // 退出当前主程序
    qApp->quit();
}

void Server::onServerStarted()
{
    // 指示灯设为"闪烁黄色"
    m_connectionStatus->setStatus(LedIndicator::BlinkingYellow);
    // 更新服务器运行状态标记
    m_isServerRunning = true;
    //调用updateServerStatus更新UI
    updateServerStatus(true);
    //记录启动日志
    appendLog(QString("[%1] 服务器开始监听")
                  .arg(QDateTime::currentDateTime().toString("yyyy-MM-dd HH:mm:ss")));
}

void Server::onServerStopped()
{
    //指示灯设为"闪烁红色"
    m_connectionStatus->setStatus(LedIndicator::BlinkingRed);
    //更新服务器运行状态标记
    m_isServerRunning = false;
    //调用updateServerStatus更新UI
    updateServerStatus(false);
    //记录停止日志
    appendLog(QString("[%1] 服务器已停止")
                  .arg(QDateTime::currentDateTime().toString("yyyy-MM-dd HH:mm:ss")));
}

void Server::onClientConnected(const QString &clientId)
{
    //指示灯设为"闪烁绿色"
    m_connectionStatus->setStatus(LedIndicator::BlinkingGreen);
    //日志提示新客户端连接
    ui->chat_frame->appendPlainText("✅ 有新的客户端连接...");
    //记录客户端ID和连接时间
    appendLog(QString("[%1] 客户端连接: %2")
                  .arg(QDateTime::currentDateTime().toString("yyyy-MM-dd HH:mm:ss"))
                  .arg(clientId));

}

void Server::onClientDisconnected(const QString &clientId)
{
    //若所有客户端都断开
    if(m_webSocketServer->getClientCount() == 0){
        m_connectionStatus->setStatus(LedIndicator::BlinkingRed);//指示灯设为"闪烁红色"
    }
    //记录客户端断开日志
    appendLog(QString("[%1] 客户端断开: %2")
                  .arg(QDateTime::currentDateTime().toString("yyyy-MM-dd HH:mm:ss"))
                  .arg(clientId));

}

void Server::onErrorOccurred(const QString &errorMessage)
{
    //记录错误信息和时间
    appendLog(QString("[%1] 错误: %2")
                  .arg(QDateTime::currentDateTime().toString("yyyy-MM-dd HH:mm:ss"))
                  .arg(errorMessage));
}

// 处理来自客户端的数据
// NetworkMessage为自定义消息类，详细可去networkprotocol.h中查看学习
void Server::onMessageReceived(const NetworkMessage &message)
{
    // 处理接收到的消息,比如消息类型为6，表示绘图操作；消息类型为12，表示连接检测（Heartbeat）
    appendLog(QString("[%1] 收到消息: 类型=%2, 发送者=%3")
                  .arg(QDateTime::currentDateTime().toString("yyyy-MM-dd HH:mm:ss"))
                  .arg(message.type)
                  .arg(message.senderId));
}

//主要作用就是封装了一个函数来处理服务器开启或者关闭时，对各种按钮可使用状态的调整。
void Server::updateServerStatus(bool isRunning)
{
    m_isServerRunning = isRunning;

    // 更新按钮状态
    ui->listen_btn->setEnabled(!isRunning);
    ui->close_btn->setEnabled(isRunning);
    ui->ip_text->setEnabled(!isRunning);
    ui->port_box->setEnabled(!isRunning);

    // 更新状态标签
    if (isRunning) {
        int clientCount = m_webSocketServer->getClientCount();
        ui->status_label->setText(QString("服务器状态: 运行中 (%1 个客户端连接)").arg(clientCount));
        ui->status_label->setStyleSheet("QLabel { color: green; font-weight: bold; }");
    } else {
        ui->status_label->setText("服务器状态: 未启动");
        ui->status_label->setStyleSheet("QLabel { color: gray; font-weight: bold; }");
    }
}

//其实就是给ui->chat_frame加一行信息
void Server::appendLog(const QString &message)
{
    // 添加到日志显示区域（假设您有一个QTextEdit或QPlainTextEdit用于显示日志）
    // 如果您的UI中没有日志显示控件，可以添加一个或者使用其他方式显示
    if (ui->chat_frame) {
        ui->chat_frame->appendPlainText(message);
    } else {
        qDebug() << message; // 如果没有UI控件，输出到控制台
    }
}


