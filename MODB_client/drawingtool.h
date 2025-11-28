// drawingtool.h
#ifndef DRAWINGTOOL_H
#define DRAWINGTOOL_H

#include <QObject>
#include <map>
#include <iostream>
#include <QVariantMap>
#include <QGraphicsScene>
#include <QInputDialog>
#include <QGraphicsSceneMouseEvent>

#include "networkprotocol.h"

class DrawingTool : public QObject
{
    Q_OBJECT
public:
    //绘画工具的枚举类型：
    enum ToolType { Pencil, Line, Rectangle, Ellipse, Text, Select, Eraser };

    void setPen(const QPen &pen) { m_pen = pen; }
    void setBrush(const QBrush &brush) { m_brush = brush; }

    explicit DrawingTool(QGraphicsScene *scene, QObject *parent = nullptr);
    void setCurrentTool(ToolType tool);

    // 处理鼠标按下、移动、释放事件，触发对应工具的绘图逻辑
    void mousePressEvent(QGraphicsSceneMouseEvent *event);
    void mouseMoveEvent(QGraphicsSceneMouseEvent *event);
    void mouseReleaseEvent(QGraphicsSceneMouseEvent *event);

    void setFontWeight(int font_size){
        this -> font_weight = font_size;
    }
    void setPenColor(const QColor &color);
    void setPenWidth(int width);
    void setBrushColor(const QColor &color);
    void setTextColor(const QColor &color);
    void setFull(const bool is_full){this -> is_full = is_full;}
    void setEraser(const bool & is_eraser){this ->m_isErasing = is_eraser;}
    QColor currentPenColor() const;
    QColor currentBrushColor() const;
    QColor currentTextColor() const;

    ToolType getToolType(){
        return m_currentTool;
    }
    bool getIsEraser(){
        return this -> m_isErasing;
    }

    void clearScene();  // 清除场景
    void undo();  // 撤销
    void redo();  // 重做
    void saveState();  // 保存当前状态
    void restoreState(const QList<QGraphicsItem*>& state); //从指定状态恢复场景

    // 添加网络相关方法
    void setOnlineMode(bool online);
    bool isOnlineMode() const;

    // 获取当前操作数据,获取当前绘图操作的数据（坐标、样式等）和类型（用于网络同步）
    QVariantMap getCurrentOperationData(QGraphicsItem* finishedItem) const;
    DrawingOperationType getCurrentOperationType() const;//返回值是一个枚举类型，具体的绘画操作
    // 添加处理网络操作的方法
    void processNetworkOperation(const DrawingOperation &operation);


public slots:
    // void undoErase();


signals:
    void toolChanged(DrawingTool::ToolType newTool); //工具类型变化时触发
    void contentModified(); //绘图内容修改时触发
    void sceneCleared(); // 场景清空时触发

    // 添加网络操作信号
    void drawingOperationCreated(const DrawingOperation &operation); //本地绘图操作生成时触发（用于发送到网络）
    void clearSceneRequested(); //清空场景请求（用于网络同步）
    void undoRequested(); //撤销 / 重做请求（用于网络同步）
    void redoRequested();
    void undoRequestedWithData(const DrawingOperation &operation);
    void redoRequestedWithData(const DrawingOperation &operation);

private:
    QGraphicsScene *m_scene; //关联的绘图场景，所有图形项都添加到该场景
    QGraphicsPathItem *m_currentPath; //铅笔工具绘制的当前路径项
    ToolType m_currentTool; //当前选中的绘图工具（枚举：铅笔、直线等）
    QPen m_pen; //画笔，控制线条颜色、宽度、样式等
    QBrush m_brush; //画刷，控制图形填充颜色和样式
    QColor m_textColor; //文本工具的文字颜色
    bool is_full; //标记图形是否填充（矩形、椭圆）
    int pen_width; //画笔宽度（备用，实际主要通过 m_pen 控制）
    int font_weight; //文本工具的字体大小

    QGraphicsItem *m_tempItem; //临时图形项（如绘制中的直线、橡皮擦预览）

    QPointF m_startPoint; // QPointF 表示一个浮点精度的二维坐标点
    QPointF m_endPoint; //绘图的起点和终点坐标（鼠标交互时更新）
    bool m_isDrawing; //标记是否正在绘图（鼠标按下到释放的过程）

    // 各个工具的绘制方法,这里传入的是由client进行坐标转换的数据
    void drawPencil(QGraphicsSceneMouseEvent *event); //铅笔
    void drawLine(QGraphicsSceneMouseEvent *event); //直线
    void drawRectangle(QGraphicsSceneMouseEvent *event); //三角？
    void drawEllipse(QGraphicsSceneMouseEvent *event); //椭圆
    void drawText(QGraphicsSceneMouseEvent *event); //文本

    QList<QGraphicsItem*> m_erasedItems; // 存储被橡皮擦除的图形项（用于撤销）
    bool m_isErasing;                    // 标记是否正在擦除操作
    // 橡皮擦方法
    void eraseAtPosition(const QPointF &position); //擦除指定位置的图形项
    void drawEraser(QGraphicsSceneMouseEvent *event); // 显示橡皮擦预览

    // 用于保存撤销和重做结果
    QList<QList<QGraphicsItem*>> m_undoStack;  // 撤销栈，存储历史绘图状态（用于撤销）
    QList<QList<QGraphicsItem*>> m_redoStack;  // 重做栈，存储撤销的状态（用于重做）


    bool m_isOnlineMode; //标记是否为在线模式（协作模式）
    // 添加网络绘图相关的辅助方法
    //下面是绘图工具的网络版本：
    QGraphicsPathItem *m_currentNetworkPath; // 在线模式下接收的网络路径项
    void drawNetworkPath(const QVariantMap &data);
    void drawNetworkLine(const QVariantMap &data);
    void drawNetworkRectangle(const QVariantMap &data);
    void drawNetworkEllipse(const QVariantMap &data);
    void addNetworkText(const QVariantMap &data);
    void performNetworkErase(const QVariantMap &data);
    bool isPathIntersecting(QGraphicsPathItem* pathItem, const QRectF& eraserArea);
    bool isLineIntersectingRect(const QPointF& p1, const QPointF& p2, const QRectF& rect);
    void processNetworkUndo(const QVariantMap &data);
    void processNetworkRedo(const QVariantMap &data);

    QList<QGraphicsItem*> getCurrentSceneState() const;//获取当前场景的状态（图形项列表，用于状态保存）
};

#endif // DRAWINGTOOL_H
