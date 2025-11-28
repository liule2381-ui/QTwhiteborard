#ifndef CLIENT_H
#define CLIENT_H

#include <QMainWindow>

#include <QButtonGroup>
#include <drawingtool.h>
#include <QToolButton>
#include <QMouseEvent>
#include <QColorDialog>
#include <QFileInfo>
#include <QMessageBox>
#include <QHBoxLayout>
#include <QVBoxLayout>
#include <QDockWidget>
#include <QGraphicsLineItem>

#include <iostream>

#include "filemanager.h"
#include "helpmanager.h"
#include "websocketmanager.h"
#include "connectdialog.h"
#include "roomdialog.h"
#include "ledindicator.h"
#include "chatdialog.h"

QT_BEGIN_NAMESPACE
namespace Ui {
class Client;
}
QT_END_NAMESPACE

class Client : public QMainWindow
{
    Q_OBJECT

public:
    //构造
    Client(QWidget *parent = nullptr);
    //析构
    ~Client();

    //更新颜色显示控件，更新颜色显示控件（如工具栏的颜色指示器），展示当前选中的颜色。
    void updateColorDisplay(const QColor &color);
    //获取帮助管理器（HelpManager）的指针，用于访问帮助相关功能。
    HelpManager* getHelpManager() const { return m_helpManager; }
protected:
    //事件过滤器，用于拦截并处理特定对象（如绘图区域）的事件（如鼠标事件），实现自定义交互逻辑。
    bool eventFilter(QObject *watched, QEvent *event) override;
    //窗口大小改变时触发的事件处理函数，通常用于调整内部组件（如绘图区域、工具栏）的布局。
    void resizeEvent(QResizeEvent *event) override;
    //获取本地主机的 IP 地址，用于显示或网络连接。
    QString getLocalIp();
    //将套接字状态（如连接中、已连接）转换为字符串，便于在 UI 上显示网络状态。
    QString getSocketStateString(QAbstractSocket::SocketState state);

private slots:
    void on_pen_btn_clicked();//画笔工具按钮点击事件，切换到画笔绘图模式。

    void on_line_btn_clicked();//直线工具按钮点击事件，切换到绘制直线模式。

    void on_elli_btn_clicked();//椭圆工具按钮点击事件，切换到绘制椭圆模式。

    void on_text_btn_clicked();//文本工具按钮点击事件，切换到添加文本模式。

    void on_rect_btn_clicked();//矩形工具按钮点击事件，切换到绘制矩形模式。

    void on_zoom_big_btn_clicked();//放大按钮点击事件，放大画布显示比例。

    void on_zoom_small_btn_clicked();//缩小按钮点击事件，缩小画布显示比例。

    void onColorBtnClicked();//颜色选择按钮点击事件，打开颜色对话框并更新当前绘图颜色。

    void on_is_full_btn_clicked();//切换形状是否填充（如矩形、椭圆是否填充内部颜色）。

    void on_linew_spinBox_valueChanged(int arg1);//线宽 SpinBox 值改变时，更新当前绘图工具的线宽。

    void on_eraser_btn_clicked();//橡皮擦工具按钮点击事件，切换到擦除模式。

    // 简化的菜单槽函数
    void on_newFile(); //新建文件，清空当前画布并重置文件状态。
    void on_openFile(); //打开文件对话框，加载本地绘图文件（如自定义格式或图片）。
    void on_saveFile(); //保存当前画布内容到已打开的文件（若未保存过则触发 “另存为”）。
    void on_saveAsFile(); //打开 “另存为” 对话框，指定路径保存画布内容。
    void on_exportImage(); //将当前画布内容导出为图片格式（如 PNG、JPG）。
    void on_clearAction();  // 清除画布上的所有内容。
    void on_redoAction();   // 重做上一步被撤销的操作。
    void on_toggleGridAction(); //切换画布网格的显示 / 隐藏状态。
    void onAboutTriggered(); //触发 “关于” 对话框，显示软件简介、版权等信息。
    void onHelpTriggered(); //触发帮助文档显示（通过HelpManager实现）。

    void onVersionTriggered();  // 显示当前软件版本信息。
    void onCheckForUpdates();   // 检查是否有新版本更新。

    void onUpdateAvailable(const QString &currentVersion, const QString &latestVersion); //当检测到更新时，处理并显示当前版本与最新版本信息。

    // 在线管理模块
    void onConnectedToServer(); //成功连接到服务器时的处理（如更新连接状态、加入房间）。
    void onDisconnectedFromServer(); //与服务器断开连接时的处理（如更新状态、提示用户）。
    void onConnectionError(const QString &error); //处理连接错误，显示错误信息。
    void onDrawingOperationReceived(const DrawingOperation &operation);
    void onClearSceneReceived(); //接收服务器的清除画布指令，清空本地画布。
    void onJoinRoomClicked();//触发加入房间操作（如弹出房间对话框，输入房间 ID）。
    void onConnectToServerClicked();//触发连接服务器操作（如弹出连接对话框，输入 IP 和端口）。

    // 添加缺失的方法实现
    void onDrawingOperationCreated(const DrawingOperation &operation); //本地创建绘图操作后，发送到服务器同步给其他客户端。
    void onClearSceneRequested(); //接收服务器的清除画布指令，清空本地画布。
    void onUndoRequested(); //本地请求撤销操作，并通知服务器同步。
    void onRedoRequested(); //本地请求重做操作，并通知服务器同步。
    void onUndoRequestReceived(); //接收其他客户端的撤销请求，执行本地撤销。
    void onRedoRequestReceived(); //接收其他客户端的重做请求，执行本地重做。
    void setOnlineMode(bool online); //设置在线 / 离线模式，切换功能可用性（如在线时启用协作，离线时仅本地操作）。

    void disconnectClient(); //主动断开与服务器的连接。
    void recvError(const QString&errorMessage); //接收并显示网络错误信息。

    void onChatActionTriggered();  // 触发打开聊天对话框的操作。
    void onChatMessageSent(const QString &message);  // 发送聊天消息到服务器，同步给房间内其他用户。
    void onChatMessageReceived(const QString &senderId, const QString &message);  // 接收其他用户的聊天消息并显示在聊天对话框中。

    void onUserInfoActionTriggered();  // 触发显示当前用户信息的操作。
    void onClientListReceived(const QList<QJsonObject> &clients);//接收当前房间的客户端列表并更新显示。
    void onUserJoined(const QString &userId, const QString &userName, int role); //处理新用户加入房间的事件（更新用户列表）。
    void onUserLeft(const QString &userId); //处理用户离开房间的事件（从列表中移除）。

    void on_font_weight_valueChanged(int arg1); //字体粗细 SpinBox 值改变时，更新当前文本工具的字体粗细。

    void onUndoRequestedWithData(const DrawingOperation &operation); //带数据的撤销请求（可能用于恢复特定操作）。
    void onRedoRequestedWithData(const DrawingOperation &operation); //带数据的重做请求。

private:
    Ui::Client *ui;
    DrawingTool * m_drawingTool;  //绘图工具核心类，封装了绘图逻辑（画笔、直线、矩形等形状绘制）、撤销 / 重做、绘图状态管理，接收鼠标事件并生成绘图操作。

    // 标记形状工具（矩形、椭圆）是否填充内部颜色（true填充，false仅绘制边框）。
    bool is_full;

    FileManager *m_fileManager; //文件管理器，处理本地文件操作：新建、打开、保存绘图文件（自定义格式）、导出为图片（PNG/JPG），并跟踪文件修改状态。

    void updateGrid();  // （私有函数）：根据m_showGrid状态更新网格显示。
    bool m_showGrid;    // 是否显示网格

    HelpManager *m_helpManager;  //助管理器，负责显示帮助文档、关于信息、版本号，以及检查软件更新。

    // 在线管理
    WebSocketManager *m_webSocketManager; //网络通信管理器，负责与服务器建立 WebSocket 连接、发送 / 接收消息（绘图操作、聊天信息、用户状态等），是在线协作的核心模块。
    bool m_isOnlineMode; //标记当前是否为在线模式（true表示已连接服务器并加入房间，启用协作功能；false表示离线，仅本地绘图）。
    QString m_currentRoomId; //	记录当前加入的房间 ID（在线模式下，用于标识协作房间，绘图操作和聊天消息仅在同一房间内同步）。
    QString m_userName; //记录当前用户的用户名（用于在房间内标识身份，显示在用户列表和聊天消息中）。
    LedIndicator *m_connectionStatus;  //连接状态指示灯（自定义控件），显示与服务器的连接状态（如绿色闪烁表示已连接，红色表示断开），通常放在状态栏。

    // IP和端口
    QString ip;
    qint64 port;

    // 同一房间的不同客户端之前的聊天框
    ChatDialog *m_chatDialog;



    void setupUserListWidget();        // 初始化用户列表控件（如创建停靠窗口、列表组件）。
    void updateUserListDisplay();      // 根据m_currentRoomUsers更新用户列表的显示内容。
    void toggleUserListVisibility();   // 切换用户列表（停靠窗口）的显示 / 隐藏状态。

    QMap<QString, QJsonObject> m_currentRoomUsers; // 当前房间用户列表
    QListWidget *m_userListWidget;     // 用户列表显示控件
    QDockWidget *m_userListDock;       // 用户列表停靠窗口
    bool m_userListVisible;            // 用户列表是否可见
};
#endif // CLIENT_H
