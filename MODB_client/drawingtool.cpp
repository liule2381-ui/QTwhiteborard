// drawingtool.cpp
#include "drawingtool.h"
#include <QGraphicsLineItem>
#include <QGraphicsRectItem>
#include <QGraphicsEllipseItem>
#include <QGraphicsTextItem>
#include <QPen>

DrawingTool::DrawingTool(QGraphicsScene *scene, QObject *parent)
    : QObject(parent), m_scene(scene), m_currentTool(Pencil), m_tempItem(nullptr),
    m_isOnlineMode(false) // 默认离线模式
    , m_currentNetworkPath(nullptr)
{
    // 初始化画笔和画刷
    m_pen.setColor(Qt::black);
    m_pen.setWidth(2);
    m_pen.setStyle(Qt::SolidLine);
    m_pen.setCapStyle(Qt::RoundCap);
    m_pen.setJoinStyle(Qt::RoundJoin);

    m_brush.setColor(Qt::transparent);
    m_brush.setStyle(Qt::NoBrush);

    is_full = false;
    pen_width = 1;

    m_isErasing = false;
    m_erasedItems.clear();

    m_currentPath = nullptr;
    font_weight = 12;
}

void DrawingTool::setCurrentTool(ToolType tool)
{
    // 清理之前的临时项
    //因为不同类型绘画工具使用同一个临时变量存储绘画内容
    if (m_tempItem) {
        m_scene->removeItem(m_tempItem);
        delete m_tempItem;
        m_tempItem = nullptr;
    }

    // 重置橡皮擦状态
    if (m_currentTool == Eraser) {
        m_isErasing = false;
    }
    // 设置当前操作工具，比如文本，绘制矩形，椭圆等类型
    m_currentTool = tool;
    emit toolChanged(tool);
}


//也就是说，对于同一个鼠标事件，该信息首先通过转换（以函数调用的形式），将数据传给了 m_drawingTool，并执行其绘图函数操作。
//随后return QMainWindow::eventFilter(watched, event);（以事件传递形式），将数据发送给了”视口“做处理。
//二者并不冲突，只是同一个鼠标事件发送给了两个不同对象。
//绘图工具负责对图形进行绘制，而视口这管理鼠标与视口的交互（拖动，放大缩小等）
//这里mousePressEvent只是普通的成员函数，并不是对事件处理函数的重写.(其他鼠标操作同理)

/*
 mousePressEvent（按下）记录起点 → 确定绘图的基准；
 mouseMoveEvent（移动）记录终点 → 实时更新图形预览；
 mouseReleaseEvent（释放）记录终点 → 固定图形的最终状态。
*/

/*
 在绘图工具中，起点和终点的存储依赖于类的成员变量（即类内部声明的全局变量），
 这些变量的生命周期与DrawingTool对象一致，
 因此能在不同的鼠标事件（按下、移动、释放）中被共享和访问。
*/


//不同类型图形（直线、矩形、椭圆、文本、铅笔路径）的创建过程，均遵循 “鼠标按下初始化 → 鼠标移动更新 → 鼠标释放确认” 的核心生命周期
void DrawingTool::mousePressEvent(QGraphicsSceneMouseEvent *event)
{
    // 绘制图形首先按下的是左键
    if (event->button() != Qt::LeftButton) return;
    // 获得当前的起始坐标
    m_startPoint = event->scenePos();
    m_isDrawing = true;
    //检查当前的绘画工具：
    switch (m_currentTool) {
    case Line:
        drawLine(event);
        break;
    case Rectangle:
        drawRectangle(event);
        break;
    case Ellipse:
        drawEllipse(event);
        break;
    case Text:
        drawText(event);
        break;
    case Eraser:
        m_isErasing = true;
        // 保存橡皮擦操作前的状态
        saveState();
        // 显示橡皮擦预览区域
        drawEraser(event);
        // 执行擦除操作
        eraseAtPosition(event->scenePos());
        break;
    default:
        break;
    }
}

/*当用户按住鼠标并移动时，操作系统会持续向程序发送 “鼠标移动” 事件（QEvent::MouseMove）
 * Qt 的事件循环会捕获这些事件，并将其传递给对应的事件处理函数 ——mouseMoveEvent。*/

/* 绘图工具的 mouseMoveEvent 函数是否执行绘图操作，取决于当前工具类型和绘图状态标志位（如 m_isDrawing、m_isErasing）。
 * 由于鼠标未按下，这些标志位未被激活，因此不会执行任何绘图相关操作：*/


//鼠标移动更新，移动时更新初始化创建好的m_tempItem
void DrawingTool::mouseMoveEvent(QGraphicsSceneMouseEvent *event)
{
    // 鼠标移动的终点坐标位置
    m_endPoint = event->scenePos();

    switch (m_currentTool) {
    case Pencil:
        //画笔是需要一直更新的，直接画就行,即经过的地方都要画，不涉及更近图形的逻辑
        drawPencil(event);
        break;
    case Line:
        if (m_tempItem) {
            //这里创建的是指针，实际上就是修改的m_tempItem
            //是否需要考虑“悬空指针”的问题呢？ 不考虑，因为m_tempItem的生命周期和对象一致
            QGraphicsLineItem *line = qgraphicsitem_cast<QGraphicsLineItem*>(m_tempItem);
            line->setLine(QLineF(m_startPoint, m_endPoint));
            line->setPen(m_pen);
        }
        break;
    case Rectangle:
        if (m_tempItem) {
            //根据移动的坐标，重新绘制图形
            QGraphicsRectItem *rect = qgraphicsitem_cast<QGraphicsRectItem*>(m_tempItem);
            QRectF newRect(m_startPoint, m_endPoint);
            rect->setRect(newRect.normalized());
            rect->setPen(m_pen);
        }
        break;
    case Ellipse:
        if (m_tempItem) {
              //根据移动的坐标，重新绘制图形
            QGraphicsEllipseItem *ellipse = qgraphicsitem_cast<QGraphicsEllipseItem*>(m_tempItem);
            QRectF newRect(m_startPoint, m_endPoint);
            ellipse->setRect(newRect.normalized());
            ellipse->setPen(m_pen);
        }
        break;
    case Eraser:
        // 显示橡皮擦预览区域
        drawEraser(event);
        // 如果正在擦除，执行擦除操作
        if (m_isErasing && (event->buttons() & Qt::LeftButton)) {
            eraseAtPosition(event->scenePos());
        }
        break;
    default:
        break;
    }
}

//鼠标释放，保存最终的图形，进行显示即可。
void DrawingTool::mouseReleaseEvent(QGraphicsSceneMouseEvent *event)
{
    m_endPoint = event->scenePos();
    m_isDrawing = false;
    //这里做一些初始化，橡皮擦是在鼠标点击/移动式进行擦除的，释放就将橡皮擦的状态和临时对象的状态重置即可。
    if (m_currentTool == Eraser) {
        m_isErasing = false;
        if (m_tempItem) {
            m_scene->removeItem(m_tempItem);
            delete m_tempItem;
            m_tempItem = nullptr;
        }

        // 橡皮擦操作完成，保存状态
        saveState();

        // 如果是网络模式，发送橡皮擦操作
        if (m_isOnlineMode) {
            DrawingOperation operation;
            operation.opType = DOT_Erase;
            operation.data = QVariantMap{
                {"positionX", event->scenePos().x()},
                {"positionY", event->scenePos().y()},
                {"eraserSize", m_pen.width() + 10}
            };
            // 只要绘制之后，鼠标释放之后就会通过消息发送给客户端，然后将消息自动发送给服务端，并广播其他客户端
            emit drawingOperationCreated(operation);
        }
        // 通知内容已修改
        emit contentModified();
    }
    else if (m_tempItem && m_currentTool != Pencil && m_currentTool != Eraser) {
        // 对于形状工具，释放鼠标时完成绘制
        QGraphicsItem* finishedItem = m_tempItem;
        m_tempItem = nullptr;

        // 确保当前绘制的结果被正确添加到场景
        if (!m_scene->items().contains(finishedItem)) {
            m_scene->addItem(finishedItem);
        }

        // 如果是网络模式，发送绘图操作
        if (m_isOnlineMode) {
            DrawingOperation operation;
            std::cout<<"m_currentTool = "<<m_currentTool<<std::endl;
            // 获得当前的状态，然后执行相应的操作
            operation.opType = getCurrentOperationType();
            //这里会传回一个QVariantmap类型
            operation.data = getCurrentOperationData(finishedItem);
            emit drawingOperationCreated(operation);
        }

        // 保存当前状态（用于撤销）,每次绘画完图形都要保存一下
        saveState();

        // 通知内容已修改
        emit contentModified();
    }
    else if (m_currentTool == Pencil && m_currentPath) {
        // 铅笔绘图完成
        if (m_isOnlineMode) {
            DrawingOperation operation;
            operation.opType = DOT_EndStroke;// 结束笔画

            operation.data = QVariantMap();
            //这里需要强制转换
            operation.data.insert("path", QVariant::fromValue(m_currentPath->path()));
            operation.data.insert("penColor", m_pen.color());
            operation.data.insert("penWidth", m_pen.width());

            emit drawingOperationCreated(operation);
        }

        // 铅笔绘图完成
        m_currentPath = nullptr;

        // 保存当前状态（用于撤销）
        saveState();
        // 通知内容已修改
        emit contentModified();
    }
}

// 在铅笔绘图的mouseMoveEvent中添加
//在铅笔工具的 drawPencil 函数中，虽然没有显式使用 m_isDrawing 标志位，
//但通过 event->buttons() & Qt::LeftButton 的判断，实现了与 m_isDrawing 相同的核心逻辑 ——判断用户是否正在按住左键绘图.
//铅笔工具的逻辑设计选择了 “直接依赖事件状态” 而非 “手动维护标志位”，原因有两个：
//1. 铅笔工具的 “连续性” 需要更实时的状态判断:event->buttons() 直接反映了当前事件发生时的按键状态（实时、准确），
//而 m_isDrawing 是手动设置的标志位（按下时设为 true，释放时设为 false）。
//2,代码逻辑的 “自包含性” 更优:这种设计减少了对类成员变量的依赖，降低了状态同步错误的可能性。


//要注意，铅笔绘图并不需要严格遵循“预创建->实时更新->最终确定”这样一个完整过程
//在鼠标点击并且移动时就记录其路径进行绘制,松开时保存即可
//这也就解释了为什么鼠标点击的函数中不对Pencil做处理
void DrawingTool::drawPencil(QGraphicsSceneMouseEvent *event)
{
    if (event->buttons() & Qt::LeftButton) {
        //如果现在没有绘画记录，就创建一个
        if (!m_currentPath) {
            m_currentPath = new QGraphicsPathItem();// 创建路径项（存储铅笔轨迹）
            QPainterPath path;
            path.moveTo(m_startPoint);// 路径起点设为鼠标按下时的坐标（m_startPoint）
            m_currentPath->setPath(path);
            m_currentPath->setPen(m_pen);
            m_scene->addItem(m_currentPath);// 添加到场景，用户可见
            //这里只有两种可能，第一次画线条，加入到幕布中，否则该线条一定在场景中，更新即可。

            // 发送开始笔画消息
            if (m_isOnlineMode) {
                DrawingOperation operation;
                operation.opType = DOT_BeginStroke;
                operation.data = QVariantMap{
                    {"startX", m_startPoint.x()},
                    {"startY", m_startPoint.y()},
                    {"penColor", m_pen.color()},
                    {"penWidth", m_pen.width()}
                };
                emit drawingOperationCreated(operation);
            }
        }
        //获取当前路径（已有的轨迹）
        QPainterPath path = m_currentPath->path();
        //获取当前鼠标在场景中的位置（实时坐标）
        QPointF currentPos = event->scenePos();
        //从路径上次的终点，绘制一条线段到当前位置（扩展轨迹）-动态展示步骤1
        path.lineTo(currentPos);
        // 更新路径项的路径（刷新显示）-动态展示步骤2,这两行语句实现了实时更新
        m_currentPath->setPath(path);

        // 发送添加点消息
        if (m_isOnlineMode) {
            DrawingOperation operation;
            operation.opType = DOT_AddPoint;
            operation.data = QVariantMap{
                {"x", currentPos.x()},
                {"y", currentPos.y()}
            };
            emit drawingOperationCreated(operation);
        }
    } else {
        // 结束笔画
        if (m_currentPath && m_isOnlineMode) {
            DrawingOperation operation;
            operation.opType = DOT_EndStroke;
            operation.data = QVariantMap{
                {"path", QVariant::fromValue(m_currentPath->path())},
                {"penColor", m_pen.color()},
                {"penWidth", m_pen.width()}
            };
            emit drawingOperationCreated(operation);
        }
        m_currentPath = nullptr;
    }
}

// 直线绘图
void DrawingTool::drawLine(QGraphicsSceneMouseEvent *event)
{
    //这里开始判断是否进行绘画，只有m_isDrawing是true时才会进行绘画，即只有鼠标左键点击了才会进行绘画
    //如果只是移动鼠标，此时虽然事件传入，但是并不会执行对应的绘画操作。
    if (!m_isDrawing) return;

    if (m_tempItem) {//如果已经存在则在基础上做修改
        QGraphicsLineItem *line = qgraphicsitem_cast<QGraphicsLineItem*>(m_tempItem);
        if (line) {
            line->setLine(QLineF(m_startPoint, m_endPoint));
            line->setPen(m_pen);  // 使用当前画笔
        }
    } else {//如果没有就创建一个再赋值
        QGraphicsLineItem *line = new QGraphicsLineItem(QLineF(m_startPoint, m_endPoint));
        line->setPen(m_pen);  // 使用当前画笔
        // 把修改的结果添加到布局中，从而达到绘制的效果
        m_scene->addItem(line);
        m_tempItem = line;
    }
}

// 矩形绘图
void DrawingTool::drawRectangle(QGraphicsSceneMouseEvent *event)
{
    //这里开始判断是否进行绘画，只有m_isDrawing是true时才会进行绘画，即只有鼠标左键点击了才会进行绘画
    //如果只是移动鼠标，此时虽然事件传入，但是并不会执行对应的绘画操作。
    if (!m_isDrawing) return;

    QRectF rect(m_startPoint, m_endPoint);
   // normalized() 方法的作用是 规范化矩形，确保矩形的宽度和高度都是正值
    rect = rect.normalized();

    if (m_tempItem) {
        QGraphicsRectItem *rectItem = qgraphicsitem_cast<QGraphicsRectItem*>(m_tempItem);
        if (rectItem) {
            rectItem->setRect(rect);
            rectItem->setPen(m_pen);    // 使用当前画笔
            if(is_full){
                rectItem->setBrush(m_brush); // 使用当前画刷
            }
            /*
             这个图形项早已被 addItem 纳入场景管理，场景一直在 “监控” 它的状态 —— 当调用 setRect（更新形状）、
            setPen（更新样式）时，图形项会自动向场景发送 “属性变化” 信号，场景会触发重绘，用户能实时看到直线随鼠标拉长 / 缩短；
            */
        }
    } else {
        QGraphicsRectItem *rectItem = new QGraphicsRectItem(rect);
        rectItem->setPen(m_pen);    // 使用当前画笔
        if(is_full){
            rectItem->setBrush(m_brush); // 使用当前画刷
        }
        // 把修改的结果添加到布局中，从而达到绘制的效果
        m_scene->addItem(rectItem);
        m_tempItem = rectItem;
    }
}

// 椭圆绘图
void DrawingTool::drawEllipse(QGraphicsSceneMouseEvent *event)
{
    if (!m_isDrawing) return;

    QRectF rect(m_startPoint, m_endPoint);
    // normalized() 方法的作用是 规范化矩形，确保矩形的宽度和高度都是正值
    rect = rect.normalized();

    if (m_tempItem) {
        QGraphicsEllipseItem *ellipse = qgraphicsitem_cast<QGraphicsEllipseItem*>(m_tempItem);
        if (ellipse) {
            ellipse->setRect(rect);
            ellipse->setPen(m_pen);    // 使用当前画笔
            // 对图形进行填充
            if(is_full){
                ellipse->setBrush(m_brush); // 使用当前画刷
            }
        }
    } else {
        QGraphicsEllipseItem *ellipse = new QGraphicsEllipseItem(rect);
        ellipse->setPen(m_pen);    // 使用当前画笔
        if(is_full){
            ellipse->setBrush(m_brush); // 使用当前画刷
        }
        // 把修改的结果添加到布局中，从而达到绘制的效果
        m_scene->addItem(ellipse);
        m_tempItem = ellipse;
    }
}

// 在文本绘图中添加
void DrawingTool::drawText(QGraphicsSceneMouseEvent *event)
{
    if (event->type() == QEvent::MouseButtonPress) {
        bool ok;
        //弹出输入对话框
        QString text = QInputDialog::getText(nullptr, "编辑", "请输入文本:",
                                             QLineEdit::Normal, "", &ok);
        if (ok && !text.isEmpty()) {
            // 保存添加文本前的状态
            saveState();

            QGraphicsTextItem *textItem = new QGraphicsTextItem(text);
            textItem->setPos(event->scenePos());
            // 设置字体大小
            QFont font = textItem->font(); // 获取当前字体
            font.setPointSize(font_weight); // 设置字体大小为12磅
            textItem->setFont(font); // 应用新字体

            textItem->setDefaultTextColor(m_textColor);
            m_scene->addItem(textItem);

            // 如果是网络模式，发送文本操作
            //因为添加字体只涉及到了鼠标点击事件，所以在这里发送网络消息
            if (m_isOnlineMode) {
                DrawingOperation operation;
                operation.opType = DOT_AddText;
                operation.data = QVariantMap{
                    {"content", text},
                    {"x", event->scenePos().x()},
                    {"y", event->scenePos().y()},
                    {"fontSize", font_weight},
                    {"color", m_textColor}
                };
                emit drawingOperationCreated(operation);
            }

            // 文本添加完成，通知内容已修改
            emit contentModified();
        }
    }
}

// 替换原来的drawEraser方法
//其实就是绘制了一个小圆形一直跟随鼠标
void DrawingTool::drawEraser(QGraphicsSceneMouseEvent *event)
{
    // 这个方法现在只用于显示橡皮擦的预览效果
    if (!m_tempItem) {
       // 1. 计算橡皮擦大小：基于画笔宽度+10（让擦除范围略大于画笔，操作更友好）
        qreal eraserSize = m_pen.width() + 10;
       // 2. 创建圆形预览项：椭圆参数（x, y, 宽, 高），这里x/y设为负半宽/高，让圆心对齐鼠标位置
        QGraphicsEllipseItem *eraserPreview = new QGraphicsEllipseItem(
            -eraserSize/2, -eraserSize/2, eraserSize, eraserSize
        );

        // 设置橡皮擦预览样式
        QPen previewPen(Qt::gray, 1, Qt::DashLine);
        eraserPreview->setPen(previewPen);
        eraserPreview->setBrush(Qt::NoBrush);
        eraserPreview->setPos(event->scenePos());

        // 把修改的结果添加到布局中，从而达到绘制的效果
        m_scene->addItem(eraserPreview);
        m_tempItem = eraserPreview;
    } else {
         // 鼠标移动时，直接更新预览项的位置到当前鼠标坐标
        m_tempItem->setPos(event->scenePos());
    }
}

// 实现真正的擦除功能
void DrawingTool::eraseAtPosition(const QPointF &position)
{
    // 1. 计算橡皮擦大小：基于画笔宽度+10（让擦除范围略大于画笔，操作更友好）
    qreal eraserSize = m_pen.width() + 10;

    // 2. 创建圆形预览项：椭圆参数（x, y, 宽, 高），这里x/y设为负半宽/高，让圆心对齐鼠标位置
    QRectF eraserArea(position.x() - eraserSize/2,
                      position.y() - eraserSize/2,
                      eraserSize,
                      eraserSize);

    // 3. 设置预览样式：灰色虚线边框，无填充（避免遮挡原图，仅做提示）
    QList<QGraphicsItem*> itemsInArea = m_scene->items(eraserArea,
                                                        Qt::IntersectsItemShape,
                                                        Qt::DescendingOrder);
    /*
    eraserArea：查找的区域（擦除范围）；
    Qt::IntersectsItemShape：按图形 “实际形状” 判断相交（而非图形的边界矩形，避免误擦不相交的图形）；
    Qt::DescendingOrder：按图形 “堆叠顺序” 从上层到下层查找（优先擦除上层图形，符合绘图直觉）。
    */
    // 擦除找到的项（除了橡皮擦临时项本身）
    foreach (QGraphicsItem* item, itemsInArea) {
        if (item != m_tempItem
            && item->data(Qt::UserRole).toString() != "grid") {
            // 保存被擦除的项（用于可能的撤销）
            if (!m_erasedItems.contains(item)) {
                m_erasedItems.append(item);
            }
            // 从场景中移除项
            m_scene->removeItem(item);
        }
    }
}

void DrawingTool::setPenColor(const QColor &color)
{
    m_pen.setColor(color);
}

void DrawingTool::setPenWidth(int width)
{
    m_pen.setWidth(width);
}

void DrawingTool::setBrushColor(const QColor &color)
{
    m_brush.setColor(color);
    m_brush.setStyle(Qt::SolidPattern);
}

// 设置文本颜色
void DrawingTool::setTextColor(const QColor &color)
{
    m_textColor = color;
}

// 获取当前颜色
QColor DrawingTool::currentPenColor() const { return m_pen.color(); }
QColor DrawingTool::currentBrushColor() const { return m_brush.color(); }
QColor DrawingTool::currentTextColor() const { return m_textColor; }


// 实现撤销
// void DrawingTool::undoErase()
// {
//     if (!m_erasedItems.isEmpty()) {
//         // 如果点击撤销按钮的话，需要将之前的给恢复
//         QGraphicsItem* item = m_erasedItems.takeLast();
//         m_scene->addItem(item);
//     }
// }

// 保存当前状态到撤销栈
void DrawingTool::saveState()
{
    if (m_scene) {
        // 收集当前场景中的所有项（不包含临时项）
        QList<QGraphicsItem*> currentState;
        // 保存当前的绘制结果
        foreach (QGraphicsItem* item, m_scene->items()) {
            // 不保存临时项（如橡皮擦预览、正在绘制的临时形状）
            if (item != m_tempItem && item != m_currentPath&&
                item->data(Qt::UserRole).toString() != "grid") {
                currentState.append(item);
            }
        }

        // 只有当状态确实发生变化时才保存
        if (!m_undoStack.isEmpty()) {
            QList<QGraphicsItem*> lastState = m_undoStack.last();
            // 如果当前场景状态和之前的一样就不用发生改变或者说不用保存
            if (lastState.size() == currentState.size()) {
                // 简单检查状态是否相同（可以更复杂的状态比较）
                bool sameState = true;
                // 遍历每一个状态是否发生变化
                for (int i = 0; i < lastState.size(); ++i) {
                    if (lastState[i] != currentState[i]) {
                        sameState = false;
                        break;
                    }
                }
                if (sameState) {
                    return; // 状态相同，不保存
                }
            }
        }

        m_undoStack.append(currentState);
        qDebug() << "保存状态，撤销栈大小:" << m_undoStack.size();

        // 限制栈大小，避免内存占用过多
        if (m_undoStack.size() > 50) { // 增加到50个状态
            QList<QGraphicsItem*> removedState = m_undoStack.takeFirst();
            // 清理被移除的状态中的items（如果需要）
            foreach (QGraphicsItem* item, removedState) {
                // 注意：这里不能删除item，因为它们可能还在场景中
            }
        }
        // 清空重做栈
        m_redoStack.clear();
    }
}

// 撤销
void DrawingTool::undo()
{
    if (m_undoStack.size() > 1) {
        try {
            // 保存当前状态到重做栈
            QList<QGraphicsItem*> currentState;
            foreach (QGraphicsItem* item, m_scene->items()) {
                if (item != m_tempItem && item != m_currentPath) {
                    currentState.append(item);
                }
            }
            m_redoStack.append(currentState);

            // 移除当前状态，获取上一个状态
            m_undoStack.removeLast();
            QList<QGraphicsItem*> previousState = m_undoStack.last();

            // 恢复上一个状态
            restoreState(previousState);

            // 如果是网络模式，发送撤销请求（包含操作信息）
            if (m_isOnlineMode) {
                // 获取最后操作的信息（需要扩展实现）
                QVariantMap undoData;
                undoData["operationType"] = "last"; // 或其他标识
                // undoData["operationId"] = generateOperationId();

                DrawingOperation operation;
                operation.opType = DOT_Undo;
                operation.data = undoData;

                emit undoRequestedWithData(operation);
            }

        } catch (const std::exception& e) {
            qWarning() << "撤销操作异常:" << e.what();
        }
    }
}

// 重做
void DrawingTool::redo()
{
    qDebug() << "重做操作，重做栈大小:" << m_redoStack.size();

    if (!m_redoStack.isEmpty()) {
        try {
            // 保存当前状态到撤销栈
            QList<QGraphicsItem*> currentState;
            foreach (QGraphicsItem* item, m_scene->items()) {
                if (item != m_tempItem && item != m_currentPath) {
                    currentState.append(item);
                }
            }
            m_undoStack.append(currentState);

            // 恢复重做状态
            QList<QGraphicsItem*> nextState = m_redoStack.takeLast();
            restoreState(nextState);

            qDebug() << "重做成功，当前重做栈大小:" << m_redoStack.size();

        } catch (const std::exception& e) {
            qWarning() << "重做操作异常:" << e.what();
        } catch (...) {
            qWarning() << "重做操作发生未知异常";
        }
    } else {
        qDebug() << "无法重做：重做栈为空";
    }

    // 如果是网络模式，发送重做请求
    if (m_isOnlineMode) {
        emit redoRequested();
    }
}

// 恢复场景状态（安全的实现）
void DrawingTool::restoreState(const QList<QGraphicsItem*>& state)
{
    if (m_scene) {
        // 清除当前场景（但不删除items，因为它们可能在其他地方被引用）
        QList<QGraphicsItem*> currentItems = m_scene->items();
        foreach (QGraphicsItem* item, currentItems) {
            // 只移除非临时项
            if (item != m_tempItem && item != m_currentPath
                &&item->data(Qt::UserRole).toString() != "grid") {
                m_scene->removeItem(item);
            }
        }

        // 添加新状态的items
        foreach (QGraphicsItem* item, state) {
            // 确保item没有被删除
            if (item && !m_scene->items().contains(item)) {
                m_scene->addItem(item);
            }
        }
    }
}

// 清除场景
void DrawingTool::clearScene()
{
    if (m_scene) {
        // 保存清除前的状态
        saveState();

        // 清除场景（但不删除items）
        QList<QGraphicsItem*> items = m_scene->items();
        foreach (QGraphicsItem* item, items) {
            // 跳过标记为"grid"的项
            if (item->data(Qt::UserRole).toString() != "grid") {
                m_scene->removeItem(item);
            }
        }

        emit sceneCleared();

        // 如果是网络模式，发送清除场景请求
        if (m_isOnlineMode) {
            emit clearSceneRequested();
        }

        // 重置临时变量
        m_tempItem = nullptr;
        m_isDrawing = false;
        m_isErasing = false;
        m_currentPath = nullptr;

        // 保存空白状态
        QList<QGraphicsItem*> emptyState;
        m_undoStack.append(emptyState);
    }
}

void DrawingTool::setOnlineMode(bool online)
{
    m_isOnlineMode = online;
}

bool DrawingTool::isOnlineMode() const
{
    return m_isOnlineMode;
}

DrawingOperationType DrawingTool::getCurrentOperationType() const
{
    switch (m_currentTool) {
        case Pencil:
            return DOT_BeginStroke;
        case Line:
            return DOT_DrawLine;
        case Rectangle:
            return DOT_DrawRectangle;
        case Ellipse:
            return DOT_DrawEllipse;
        case Text:
            return DOT_AddText;
        case Eraser:
            return DOT_Erase;
        default:
            return DOT_BeginStroke;
    }
}

QVariantMap DrawingTool::getCurrentOperationData(QGraphicsItem* finishedItem) const
{
    QVariantMap data;

    switch (m_currentTool) {
        case Pencil:
            // 铅笔操作需要保存路径点
            if (m_currentPath) {
                //调用转换类型：
                data["path"] =  QVariant::fromValue(m_currentPath->path());
                //自带隐式转换：
                data["penColor"] = m_pen.color();
                data["penWidth"] = m_pen.width();
            }
            break;

        case Line:
            if (finishedItem) {
                QGraphicsLineItem *line = qgraphicsitem_cast<QGraphicsLineItem*>(finishedItem);
                if (line) {
                    data["x1"] = line->line().x1();
                    data["y1"] = line->line().y1();
                    data["x2"] = line->line().x2();
                    data["y2"] = line->line().y2();
                    data["penColor"] = m_pen.color();
                    data["penWidth"] = m_pen.width();
                }
            }
            break;

        case Rectangle:
            if (finishedItem) {
                QGraphicsRectItem *rect = qgraphicsitem_cast<QGraphicsRectItem*>(finishedItem);
                if (rect) {
                    std::cout<<"x = "<<rect->rect().x()<<" y = "<<rect->rect().y()<<std::endl;
                    std::cout<<"width = "<<rect->rect().width()<<" height = "<<rect->rect().height()<<std::endl;

                    data["x"] = rect->rect().x();
                    data["y"] = rect->rect().y();
                    data["width"] = rect->rect().width();
                    data["height"] = rect->rect().height();
                    data["penColor"] = m_pen.color();
                    data["penWidth"] = m_pen.width();
                    data["brushColor"] = m_brush.color();
                    data["isFilled"] = is_full;
                }
            }
            break;

        case Ellipse:
            if (finishedItem) {
                QGraphicsEllipseItem *ellipse = qgraphicsitem_cast<QGraphicsEllipseItem*>(finishedItem);
                if (ellipse) {
                    data["x"] = ellipse->rect().x();
                    data["y"] = ellipse->rect().y();
                    data["width"] = ellipse->rect().width();
                    data["height"] = ellipse->rect().height();
                    data["penColor"] = m_pen.color();
                    data["penWidth"] = m_pen.width();
                    data["brushColor"] = m_brush.color();
                    data["isFilled"] = is_full;
                }
            }
            break;

        case Text:
            // 文本操作在drawText中处理
            break;

        case Eraser:
            // 橡皮擦操作在eraseAtPosition中处理
            break;
    }

    return data;
}

// 具体的绘图操作动作
void DrawingTool::processNetworkOperation(const DrawingOperation &operation)
{
    // 在处理网络操作前保存状态
    if (operation.opType != DOT_Undo && operation.opType != DOT_Redo) {
        saveState();
    }
    switch (operation.opType) {
        case DOT_BeginStroke:
            // qDebug() << "开始笔画操作";
            break;
        case DOT_AddPoint:
            // qDebug() << "添加点操作";
            break;
        case DOT_EndStroke:
            // qDebug() << "结束笔画操作";
            if (operation.data.contains("path")) {
                // qDebug() << "包含路径数据";
                QVariant pathVar = operation.data["path"];
                if (pathVar.canConvert<QPainterPath>()) {
                    // qDebug() << "可以转换为QPainterPath";
                    QPainterPath path = pathVar.value<QPainterPath>();
                    // qDebug() << "路径元素数量:" << path.elementCount();
                }
            }
            drawNetworkPath(operation.data);
            break;
        case DOT_DrawLine:
            drawNetworkLine(operation.data);
            break;
        case DOT_DrawRectangle:
            std::cout<<"DOT DrawRectangle..."<<std::endl;
            drawNetworkRectangle(operation.data);
            break;
        case DOT_DrawEllipse:
            drawNetworkEllipse(operation.data);
            break;
        case DOT_AddText:
            addNetworkText(operation.data);
            break;
        case DOT_Erase:
            performNetworkErase(operation.data);
            break;
        case DOT_Undo:
            // 专门处理网络撤销
            processNetworkUndo(operation.data);
            break;
        case DOT_Redo:
            // 专门处理网络重做
            processNetworkRedo(operation.data);
            break;
        default:
            qDebug() << "未知的网络绘图操作类型:" << operation.opType;
        break;
    }
}


void DrawingTool::drawNetworkPath(const QVariantMap &data)
{
    std::cout << "drawNetworkPath - 开始处理网络路径" << std::endl;
    std::cout<<"drawNetworkPath"<<std::endl;
    std::cout<<"startX = "<<data["startX"].toDouble()<<" startY = "<<data["startY"].toDouble()<<std::endl;
    std::cout<<"x = "<<data["x"].toDouble()<<" y = "<<data["y"].toDouble()<<std::endl;
    // 检查是否包含路径数据
    if (data.contains("path")) {
        QVariant pathVariant = data["path"];
        if (pathVariant.canConvert<QPainterPath>()) {
            QPainterPath path = pathVariant.value<QPainterPath>();
            std::cout << "路径元素数量: " << path.elementCount() << std::endl;

            QGraphicsPathItem *pathItem = new QGraphicsPathItem(path);

            // 设置画笔属性
            QPen pen;
            if (data.contains("penColor")) {
                pen.setColor(data["penColor"].value<QColor>());
            } else {
                pen.setColor(Qt::black);
            }

            if (data.contains("penWidth")) {
                pen.setWidth(data["penWidth"].toInt());
            } else {
                pen.setWidth(2);
            }

            pen.setCapStyle(Qt::RoundCap);
            pen.setJoinStyle(Qt::RoundJoin);

            pathItem->setPen(pen);
            m_scene->addItem(pathItem);

            m_currentNetworkPath = pathItem;

            std::cout << "成功添加路径到场景" << std::endl;
            return;
        }
    }

    // 备用方法：如果路径数据是以数组形式存储的
    if (data.contains("pathArray")) {
        QPainterPath path;
        QVariantList points = data["pathArray"].toList();

        if (!points.isEmpty()) {
            QVariant firstPoint = points.first();
            if (firstPoint.canConvert<QPointF>()) {
                path.moveTo(firstPoint.toPointF());

                for (int i = 1; i < points.size(); ++i) {
                    QVariant pointVar = points[i];
                    if (pointVar.canConvert<QPointF>()) {
                        path.lineTo(pointVar.toPointF());
                    }
                }

                QGraphicsPathItem *pathItem = new QGraphicsPathItem(path);
                QPen pen(Qt::black, 2, Qt::SolidLine, Qt::RoundCap, Qt::RoundJoin);
                pathItem->setPen(pen);
                m_scene->addItem(pathItem);

                m_currentNetworkPath = pathItem;

                std::cout << "使用备用方法添加路径" << std::endl;
                return;
            }
        }
    }

    std::cout << "无法解析路径数据" << std::endl;
}

void DrawingTool::processNetworkUndo(const QVariantMap &data)
{
    if (m_undoStack.size() > 1) {
        // 保存当前状态到重做栈
        QList<QGraphicsItem*> currentState = getCurrentSceneState();
        m_redoStack.append(currentState);

        // 恢复到上一个状态
        m_undoStack.removeLast();
        QList<QGraphicsItem*> previousState = m_undoStack.last();
        restoreState(previousState);
    }
}

void DrawingTool::processNetworkRedo(const QVariantMap &data)
{
    qDebug() << "处理网络重做操作";

    if (m_redoStack.isEmpty()) {
        qDebug() << "重做栈为空，无法执行重做";
        return;
    }

    try {
        // 保存当前状态到撤销栈
        QList<QGraphicsItem*> currentState = getCurrentSceneState();
        m_undoStack.append(currentState);

        // 从重做栈获取下一个状态
        QList<QGraphicsItem*> nextState = m_redoStack.takeLast();

        // 恢复状态
        restoreState(nextState);

        qDebug() << "网络重做成功，重做栈大小:" << m_redoStack.size();

    } catch (const std::exception& e) {
        qWarning() << "网络重做操作异常:" << e.what();
    } catch (...) {
        qWarning() << "网络重做操作发生未知异常";
    }
}

QList<QGraphicsItem*> DrawingTool::getCurrentSceneState() const
{
    QList<QGraphicsItem*> currentState;

    if (!m_scene) return currentState;

    // 收集当前场景中的所有项（不包含临时项和网格）
    foreach (QGraphicsItem* item, m_scene->items()) {
        if (item != m_tempItem &&
            item != m_currentPath &&
            item != m_currentNetworkPath &&
            item->data(Qt::UserRole).toString() != "grid") {
            currentState.append(item);
        }
    }

    return currentState;
}

void DrawingTool::drawNetworkLine(const QVariantMap &data)
{
    std::cout<<"drawNetworkLine"<<std::endl;
    std::cout<<"x1 = "<<data["x1"].toDouble()<<" y1 = "<<data["y1"].toDouble()<<std::endl;
    std::cout<<"x2 = "<<data["x2"].toDouble()<<" y2 = "<<data["y2"].toDouble()<<std::endl;
    QGraphicsLineItem *line = new QGraphicsLineItem(
        data["x1"].toDouble(),
        data["y1"].toDouble(),
        data["x2"].toDouble(),
        data["y2"].toDouble()
        );
    line->setPen(QPen(
        data["penColor"].value<QColor>(),
        data["penWidth"].toInt()
        ));
    m_scene->addItem(line);
}

void DrawingTool::drawNetworkRectangle(const QVariantMap &data)
{
    std::cout<<"drawNetworkRectangle"<<std::endl;
    std::cout<<"x = "<<data["x"].toDouble()<<" y = "<<data["y"].toDouble()<<std::endl;
    std::cout<<"width = "<<data["width"].toDouble()<<" height = "<<data["height"].toDouble()<<std::endl;
    QGraphicsRectItem *rect = new QGraphicsRectItem(
        data["x"].toDouble(),
        data["y"].toDouble(),
        data["width"].toDouble(),
        data["height"].toDouble()
    );
    rect->setPen(QPen(
        data["penColor"].value<QColor>(),
        data["penWidth"].toInt()
    ));

    if (data["isFilled"].toBool()) {
        rect->setBrush(QBrush(data["brushColor"].value<QColor>()));
    }

    m_scene->addItem(rect);
}

void DrawingTool::drawNetworkEllipse(const QVariantMap &data)
{
    std::cout<<"drawNetworkEllipse"<<std::endl;
    std::cout<<"x = "<<data["x"].toDouble()<<" y = "<<data["y"].toDouble()<<std::endl;
    std::cout<<"width = "<<data["width"].toDouble()<<" height = "<<data["height"].toDouble()<<std::endl;
    QGraphicsEllipseItem *ellipse = new QGraphicsEllipseItem(
        data["x"].toDouble(),
        data["y"].toDouble(),
        data["width"].toDouble(),
        data["height"].toDouble()
    );
    ellipse->setPen(QPen(
        data["penColor"].value<QColor>(),
        data["penWidth"].toInt()
    ));

    if (data["isFilled"].toBool()) {
        ellipse->setBrush(QBrush(data["brushColor"].value<QColor>()));
    }

    m_scene->addItem(ellipse);
}

void DrawingTool::addNetworkText(const QVariantMap &data)
{
    QGraphicsTextItem *text = new QGraphicsTextItem(data["content"].toString());
    std::cout<<"addNetworkText"<<std::endl;
    std::cout<<"x = "<<data["x"].toDouble()<<" y = "<<data["y"].toDouble()<<std::endl;
    std::cout<<"text = "<<data["content"].toString().toStdString()<<std::endl;

    text->setPos(
        data["x"].toDouble(),
        data["y"].toDouble()
    );
    // 设置字体大小
    QFont font = text->font(); // 获取当前字体
    font.setPointSize(data["fontSize"].toInt()); // 设置字体大小为12磅
    text->setFont(font); // 应用新字体
    text->setDefaultTextColor(data["color"].value<QColor>());
    m_scene->addItem(text);
}

void DrawingTool::performNetworkErase(const QVariantMap &data)
{
    std::cout << "performNetworkErase" << std::endl;
    QRectF eraserArea(
        data["positionX"].toDouble() - data["eraserSize"].toDouble() / 2,
        data["positionY"].toDouble() - data["eraserSize"].toDouble() / 2,
        data["eraserSize"].toDouble(),
        data["eraserSize"].toDouble()
        );
    // 查找与指定矩形区域相交的所有图形项，比如有直线，椭圆，矩形，如果删除区域和矩形存在交集，那么“图形项”中就只有“矩形”
    QList<QGraphicsItem*> itemsInArea = m_scene->items(eraserArea, Qt::IntersectsItemShape);
    for (QGraphicsItem* item : itemsInArea) {
        if (item->data(Qt::UserRole).toString() == "grid") continue;

        // 对路径项进行精确碰撞检测
        if (QGraphicsPathItem* pathItem = qgraphicsitem_cast<QGraphicsPathItem*>(item)) {
            if (isPathIntersecting(pathItem, eraserArea)) {
                m_scene->removeItem(item);
            }
        } else if (item->shape().intersects(eraserArea)) {
            // 其他图形项的精确检测
            m_scene->removeItem(item);
        }
    }
}

bool DrawingTool::isPathIntersecting(QGraphicsPathItem* pathItem, const QRectF& eraserArea)
{
    QPainterPath path = pathItem->path();

    // 检查路径是否与橡皮擦区域相交
    if (path.intersects(eraserArea)) {
        return true;
    }

    // 更精确的检测：检查路径中的每个线段
    for (int i = 1; i < path.elementCount(); ++i) {
        QPointF p1(path.elementAt(i-1).x, path.elementAt(i-1).y);
        QPointF p2(path.elementAt(i).x, path.elementAt(i).y);

        // 检查线段是否与橡皮擦区域相交
        if (isLineIntersectingRect(p1, p2, eraserArea)) {
            return true;
        }
    }

    return false;
}

bool DrawingTool::isLineIntersectingRect(const QPointF& p1, const QPointF& p2, const QRectF& rect)
{
    // 使用Cohen-Sutherland算法检测线段与矩形相交
    // 这里简化实现，实际项目中需要完整算法
    return rect.contains(p1) || rect.contains(p2) ||
           rect.intersects(QRectF(p1, p2).normalized());
}
