#ifndef NETWORKPROTOCOL_H
#define NETWORKPROTOCOL_H

#include <QObject>
#include <QJsonObject>
#include <QJsonArray>
#include <QPainterPath>

// 确保包含所有消息类型
enum MessageType {
    MT_Unknown = 0,
    MT_JoinRequest,         // 加入房间请求
    MT_JoinResponse,        // 加入房间响应
    MT_CreateRoom,          // 创建房间请求
    MT_CreateRoomResponse,  // 创建房间响应
    MT_ClientList,          // 客户端列表
    MT_DrawingOperation,    // 绘图操作
    MT_ClearScene,          // 清除场景
    MT_UndoRequest,         // 撤销请求
    MT_RedoRequest,         // 重做请求
    MT_ChatMessage,         // 聊天消息
    MT_UserRoleChange,      // 用户角色变更
    MT_Heartbeat,           // 心跳检测
    MT_LeaveRequest,        // 离开请求
    MT_RoomList,            // 房间列表请求
    MT_RoomError            // 房间错误
};

// 确保枚举值正确
enum DrawingOperationType {
    DOT_BeginStroke = 0,    // 开始笔画
    DOT_AddPoint = 1,       // 添加点
    DOT_EndStroke = 2,      // 结束笔画
    DOT_DrawLine = 3,       // 绘制直线
    DOT_DrawRectangle = 4,  // 绘制矩形
    DOT_DrawEllipse = 5,    // 绘制椭圆
    DOT_AddText = 6,        // 添加文本
    DOT_Erase = 7           // 擦除
};

// 用户角色枚举
enum UserRole {
    UR_Viewer = 0,          // 观察者（只能查看）
    UR_Editor = 1,          // 编辑者（可以绘图）
    UR_Presenter = 2        // 演示者（可以控制其他人）
};

// 网络消息结构体
struct NetworkMessage
{
    MessageType type; //判断消息类型
    QJsonObject data; //json对象，用于存储需要的数据，例如用户id ,房间信息等。
    QString senderId; //消息id，具有唯一性
    qint64 timestamp; //时间戳

    // 添加构造函数,初始化上述信息。
    NetworkMessage() : type(MT_Unknown), timestamp(0) {}
    NetworkMessage(MessageType t, const QJsonObject &d = QJsonObject())
        : type(t), data(d), timestamp(QDateTime::currentSecsSinceEpoch()) {}

    //序列化成员函数，用于讲成员属性转化为一个json对象。处理“type，data，senderId，timestamp”封装为json
    QJsonObject toJson() const;
    //反序列化，将json对象转为为一个NetworkMessage结构体对象。解析json里的“type，data，senderId，timestamp”数据
    static NetworkMessage fromJson(const QJsonObject &json);
};

// 绘图操作数据结构
struct DrawingOperation
{
    DrawingOperationType opType; //绘图操作类型，关键是其支持QT特有的数据类型，这是为什么不用json对象的关键点,为了适配QT业务。

    //1, 首先QVariantMap是一个可以以存放QT所有标准类型的一个容器。
    //2，采用QVariantMap可以存储绘画操作中，实现存储“多样”的绘画数据。通过键值对映射的方法存储数据。
    //3，例如画线类拥有color，width，path（路径）等多种类型的属性，用QVariantMap可以将其存储在一个容器内方便查询。
    //4，这种形式与json格式类似，简化 “序列化与网络传输”—— 适配 JSON 格式。
    QVariantMap data;

    QString operationId;    // 操作唯一ID
//序列化成员函数，用于将成员属性转化为一个json对象。处理“type，data，senderId，timestamp”封装为json
    QJsonObject toJson() const;
//反序列化，将json对象转为为一个DrawingOperation结构体对象。解析json里的“opType，data，senderId”数据
    static DrawingOperation fromJson(const QJsonObject &json);
};


#endif // NETWORKPROTOCOL_H
