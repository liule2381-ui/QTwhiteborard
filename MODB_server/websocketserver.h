#ifndef WEBSOCKETSERVER_H
#define WEBSOCKETSERVER_H

#include <QObject>
#include <QtWebSockets/QWebSocketServer>
#include <QtWebSockets/QtWebSockets>
#include <QMap>
#include <map>
#include <QSet>
#include <QString>
#include <QMessageBox>
#include <iostream>

#include <QJsonArray>
#include <QJsonObject>
#include <QJsonDocument>
#include <QUuid>
#include "networkprotocol.h"

class WebSocketServer : public QObject
{
    Q_OBJECT

public:
    explicit WebSocketServer(QObject *parent = nullptr); //构造
    ~WebSocketServer(); //析构

    bool startServer(QString ip, quint16 port);
    void stopServer();
    bool isRunning() const;
    int getClientCount() const{return m_clients.size();};

    // 房间管理
    QString createRoom(const QString &roomName);    //创建房间
    bool removeRoom(const QString &roomId);         //删除房间
    QList<QString> getRoomList() const;             //获取房间列表

    void sendError(QWebSocket *socket, const QString &errorMessage);            //向指定客户端（通过socket指针）发送错误消息
    void processRoomListRequest(QWebSocket *socket);                            //向客户端返回所有房间信息
    void processLeaveRequest(QWebSocket *socket, const QJsonObject &data);      //将客户端从房间中移除，广播 “用户离开” 消息，更新房间客户端列表。
    void processHeartbeat(QWebSocket *socket, const QJsonObject &data);         //
    void processUserRoleChange(QWebSocket *socket, const QJsonObject &data);    //处理 “用户角色变更” 请求（如普通用户升级为演示者）
    void processChatMessage(QWebSocket *socket, const QJsonObject &data);       //将消息广播到房间内所有客户端，实现房间内实时聊天。
    void processUndoRequest(QWebSocket *socket, const QJsonObject &data);       //
    void processClearScene(QWebSocket *socket, const QJsonObject &data);        //处理 “清空场景” 请求（通常需演示者权限）
    void processCreateRoomRequest(QWebSocket *socket, const QJsonObject &data); //处理客户端 “创建房间” 请求
    void processRedoRequest(QWebSocket *socket, const QJsonObject &data);       //处理 “重做” 请求：从房间redoStack中取出操作，恢复到drawingHistory，广播重做操作，其他客户端同步重做。

signals:
    //与server对象交互的信号。
    void serverStarted();
    void serverStopped();
    void clientConnected(const QString &clientId);
    void clientDisconnected(const QString &clientId);
    void messageReceived(const NetworkMessage &message);
    void errorOccurred(const QString &errorMessage);

public slots:
    void broadcastMessage(const NetworkMessage &message, const QString &excludeClientId = "");

private slots:
    void onNewConnection();     //处理新连接,连接成功发出clientConnected信号，server做出相应操作
    void onClientDisconnected();
    void onTextMessageReceived(const QString &message);

private:
    // 每一个客户端对应的信息，一个客户端可以加入1个房间
    struct ClientInfo {
        QWebSocket *socket;     //用于通信的套接字，每个用户都有
        QString userId;         //用户id
        QString userName;       //用户名
        UserRole role;          //用户在会议的角色
        QString roomId;         //用户所在房间id
        QDateTime lastActive;   // 最后活动时间
    };
    // 每一个房间对应的信息，包括有哪些客户端，一个房间可以有多个客户端
    struct RoomInfo {
        QString roomId;                     //房间id
        QString roomName;                   //房间名称
        QSet<QString> clientIds;            //加入房间的用户id集合，存储不重复的用户id
        QJsonArray drawingHistory;          // 绘图历史记录
        QList<QJsonObject> undoStack;       // 撤销栈
        QList<QJsonObject> redoStack;       // 重做栈
    };

    QWebSocketServer *m_webSocketServer;            //服务器用于网络通信的socket
    QMap<QWebSocket*, ClientInfo> m_clients;        //用户容器，通过socket指针映射ClientInfo，管理客户端连接与信息。
    QMap<QString, RoomInfo> m_rooms;                //房间容器，通过通过房间 ID映射房间信息，存储现有的房间。
    QMap<QString, QWebSocket*> m_clientSockets;     //用户套接字容器，通过用户 ID 映射socket，快速查找指定用户的连接。

    void handleClientMessage(QWebSocket *socket, const NetworkMessage &message);    //处理客户端消息
    void processJoinRequest(QWebSocket *socket, const QJsonObject &data);           //处理 “加入房间” 请求（验证房间、添加客户端、同步历史数据）
    void processDrawingOperation(QWebSocket *socket, const QJsonObject &data);      //处理绘图操作（如画线、矩形），添加到房间
    void removeOperationFromHistory(const QString &roomId, const QString &operationId); //从房间历史中移除指定操作（用于撤销
    // 接收到来自客户端的数据之后，需要将数据同步到其他的客户端
    void sendToClient(QWebSocket *socket, const NetworkMessage &message);
    // 指定的客户端ID和房间ID
    QString generateClientId() const;
    QString generateRoomId() const;

    // 添加清理不活跃客户端的方法
    void cleanupInactiveClients();
    //是否加入房间，初始设置未false
    bool is_join_room;
};

#endif // WEBSOCKETSERVER_H
