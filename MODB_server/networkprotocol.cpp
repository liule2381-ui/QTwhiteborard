#include "networkprotocol.h"
#include <QDateTime>

//序列化，创建一个json对象，将数据和键值对绑定，返回该json对象
QJsonObject NetworkMessage::toJson() const
{
    QJsonObject json;
    //这里要强制转换为int类型，因为json不支持枚举类,后面可以再反序列化时转回MessageType类型。
    json["type"] = static_cast<int>(type);
    json["data"] = data;
    json["senderId"] = senderId;
    json["timestamp"] = timestamp;
    return json;
}
//反序列化，将json对象中的数据存储到NetworkMessage对象里。
//一般不涉及判断什么类型，因为序列化和反序列化一般都是同一个人写的，具体的结构都知道
NetworkMessage NetworkMessage::fromJson(const QJsonObject &json)
{
    NetworkMessage msg;
    //强制转换回MessageType
    msg.type = static_cast<MessageType>(json["type"].toInt());//这里拿出来是一个QJsonValue的值，需要用toint函数进行转换。
    msg.data = json["data"].toObject();
    msg.senderId = json["senderId"].toString();
    msg.timestamp = json["timestamp"].toInt();
    return msg;
}


QJsonObject DrawingOperation::toJson() const
{
    QJsonObject json;
    //对于属性opType，直接输入键值何其对应的数据即可。
    json["opType"] = static_cast<int>(opType);

    //而对于绘画操作的data而言，存储在一个QVariantMap里面，里面也是基于键值和数据来存储的，和json对象的存储结构类似,
    //所以，在序列化过程中data可以被视为 键值“data” 数据“一个json对象” 这么一组数据插入到外层json对象中。

    QJsonObject dataJson;
    //容器使用迭代器进行遍历
    for (auto it = data.begin(); it != data.end(); ++it) {
        // 处理特殊类型,转换QJsonValue::fromVariant不可以转化的类型：
        if (it.value().canConvert<QPainterPath>()) {
            //it.value()返回的是QVariant类型（而非直接的QPainterPath），必须通过显式转换才能获取内部存储的具体类型数据。
            //这里fromVariant无法直接转换QPainterPath类型的数据,所以需要自己转换。
            QPainterPath path = it.value().value<QPainterPath>();
            // 将路径转换为可序列化的格式
            //QPainterPath的json格式如下（json数组嵌套json对象）：
            /*
            [
                { "x": 100.0, "y": 200.0, "type": 0 },  // 起点：移动画笔到(100,200)
                { "x": 300.0, "y": 400.0, "type": 1 }   // 终点：画直线到(300,400)
            ]
            */
            QJsonArray pathArray;
            for (int i = 0; i < path.elementCount(); ++i) {
                QJsonObject point;
                point["x"] = path.elementAt(i).x;
                point["y"] = path.elementAt(i).y;
                point["type"] = path.elementAt(i).type;
                pathArray.append(point);
            }
            dataJson[it.key()] = pathArray;
        } else {
            //QJsonValue::fromVariant可以转换常见的QT数据为QJsonValue类型，注意Qcolor,Qpoint等常见类型也可以。
            //这里就不用将it.value()转换为对应类型再封装成QJsonValue了，因为fromVariant函数帮你干了这个活。
            dataJson[it.key()] = QJsonValue::fromVariant(it.value());
        }
    }
    json["data"] = dataJson;

    //这是是不是忘了对operationId进行序列化呢？

    return json;
}

DrawingOperation DrawingOperation::fromJson(const QJsonObject &json)
{
    DrawingOperation op;
    op.opType = static_cast<DrawingOperationType>(json["opType"].toInt());
    //因为序列化的时候就是Variant->Qjsonobject
    //所以反序列化的时候就是Qjsonobject->Variant
    //先读出来QJsonObject类型
    QJsonObject dataJson = json["data"].toObject();
    //再转换成QVarintMap类型
    for (auto it = dataJson.begin(); it != dataJson.end(); ++it) {
        op.data[it.key()] = it.value().toVariant();
    }
    //这里绘画id为什么没有反序列化？
    return op;
}
