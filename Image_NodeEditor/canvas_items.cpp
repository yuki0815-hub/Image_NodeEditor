#include "canvas_items.h"
#include "node_canvas.h"
#include <QGraphicsScene>
#include <QPainterPath>
#include <QGraphicsSceneMouseEvent>
#include <QTimer>
#include <QtMath>
#include <cctype>

// =========================== 工具函数 ===========================

std::string NodeItem::extract_type(const std::string& node_id) {
	// 从末尾剥离数字，剩余部分即为类型名
	size_t i = node_id.size();
	while (i > 0 && std::isdigit(static_cast<unsigned char>(node_id[i - 1])))
		--i;
	return node_id.substr(0, i);
}

QColor NodeItem::type_color(const std::string& type) {
	// 输入输出类: 读图, 导出, 显示
	if (type == "imageread" || type == "imagederive" || type == "show_image")
		return QColor(0xD4, 0xA5, 0x74);
	// 几何变换类: 缩放, 旋转, 裁剪, 尺寸调整
	if (type == "zoom" || type == "spin" || type == "tailor" || type == "autosize")
		return QColor(0x46, 0x82, 0xB4);
	// 滤波类: 模糊, 锐化
	if (type == "slur" || type == "sharpen")
		return QColor(0x20, 0xB2, 0xAA);
	// 色彩类: 亮度调整, 色相调整, 灰度化, 反相
	if (type == "bright" || type == "hue" || type == "gray" || type == "opposition")
		return QColor(0x93, 0x70, 0xDB);
	// 特征提取类: 边缘增强
	if (type == "edge")
		return QColor(0x8B, 0x00, 0x00);
	// 形态学类: 膨胀/腐蚀
	if (type == "morphology")
		return QColor(0x22, 0x8B, 0x22);
	// 合成类: 蒙版混合
	if (type == "mask")
		return QColor(0x41, 0x69, 0xE1);
	return QColor(0x80, 0x80, 0x80);
}

QString NodeItem::type_name(const std::string& type) {
	if (type == "imageread")   return QString::fromUtf8("\u8BFB\u56FE");
	if (type == "imagederive") return QString::fromUtf8("\u5BFC\u51FA");
	if (type == "show_image")  return QString::fromUtf8("\u663E\u793A");
	if (type == "zoom")        return QString::fromUtf8("\u7F29\u653E");
	if (type == "spin")        return QString::fromUtf8("\u65CB\u8F6C");
	if (type == "tailor")      return QString::fromUtf8("\u88C1\u526A");
	if (type == "slur")        return QString::fromUtf8("\u6A21\u7CCA");
	if (type == "sharpen")     return QString::fromUtf8("\u9510\u5316");
	if (type == "bright")      return QString::fromUtf8("\u4EAE\u5EA6\u8C03\u6574");
	if (type == "hue")         return QString::fromUtf8("\u8272\u76F8\u8C03\u6574");
	if (type == "mask")        return QString::fromUtf8("\u8499\u7248\u6DF7\u5408");
	if (type == "morphology")  return QString::fromUtf8("\u81A8\u80C0/\u8150\u8680");
	if (type == "gray")        return QString::fromUtf8("\u7070\u5EA6\u5316");
	if (type == "edge")        return QString::fromUtf8("\u8FB9\u7F18\u52A0\u5F3A");
	if (type == "opposition")  return QString::fromUtf8("\u53CD\u76F8");
	if (type == "autosize")    return QString::fromUtf8("\u5C3A\u5BF8\u8C03\u6574");
	return QString::fromStdString(type);
}

// =========================== NodeItem ===========================

NodeItem::NodeItem(node* n, qreal scale, QGraphicsItem* parent)
	: QGraphicsRectItem(0, 0, W * scale, H * scale, parent)
	, m_node(n), m_type(n ? extract_type(n->get_node_id()) : ""), m_scale(scale)
{
	setPos(n->get_canvas_x(), n->get_canvas_y());
	setFlag(QGraphicsItem::ItemIsMovable);
	setFlag(QGraphicsItem::ItemSendsGeometryChanges);
	update_style();
}

QRectF NodeItem::boundingRect() const {
	qreal r = 4 * m_scale;
	return QRectF(-r, 0, W * m_scale + 2 * r, H * m_scale);
}

bool NodeItem::has_input() const {
	return m_type != "imageread";
}

bool NodeItem::has_output() const {
	return m_type != "show_image" && m_type != "imagederive";
}

void NodeItem::update_style() {
	if (!m_node) return;
	QColor border;
	if (m_highlighted)
		border = QColor(0xFF, 0xD7, 0x00);       // 金色高亮
	else if (m_node->get_is_wrong())
		border = QColor(220, 50, 50);
	else
		border = type_color(m_type);
	setPen(QPen(border, 2 * m_scale));
}

QPointF NodeItem::input_point() const {
	return pos() + QPointF(0, H * m_scale / 2);
}

QPointF NodeItem::output_point() const {
	return pos() + QPointF(W * m_scale, H * m_scale / 2);
}

void NodeItem::paint(QPainter* painter, const QStyleOptionGraphicsItem*, QWidget*) {
	painter->setRenderHint(QPainter::Antialiasing);

	qreal w = W * m_scale;
	qreal h = H * m_scale;
	qreal r = R * m_scale;
	QRectF rc = QRectF(0, 0, w, h);

	// 背景圆角矩形
	painter->setBrush(QColor(245, 245, 250));
	painter->setPen(pen());
	painter->drawRoundedRect(rc, r, r);

	// 标题栏（类型专属色）
	QRectF tr = rc.adjusted(1, 1, -1, -h / 2 + 2);
	QColor tc = type_color(m_type);
	painter->setBrush(tc);
	painter->setPen(Qt::NoPen);
	painter->drawRoundedRect(tr, r, r);
	painter->drawRect(tr.adjusted(0, tr.height() - r, 0, 0));

	// 标题文字
	painter->setPen(Qt::white);
	QFont title_font("Microsoft YaHei", qMax(6.0, 10.0 * m_scale), QFont::Bold);
	painter->setFont(title_font);
	painter->drawText(tr.adjusted(4 * m_scale, 0, -4 * m_scale, 0),
		Qt::AlignVCenter | Qt::AlignLeft,
		type_name(m_type));

	// 端口圆点
	if (has_input()) {
		qreal pr = 4 * m_scale;
		painter->setPen(QPen(QColor(50, 180, 50), 1.5 * m_scale));
		painter->setBrush(QColor(50, 220, 50));
		painter->drawEllipse(QPointF(0, h / 2), pr, pr);
	}
	if (has_output()) {
		qreal pr = 4 * m_scale;
		painter->setPen(QPen(QColor(220, 50, 50), 1.5 * m_scale));
		painter->setBrush(QColor(255, 80, 80));
		painter->drawEllipse(QPointF(w, h / 2), pr, pr);
	}

	// 状态文字
	QRectF sr = rc.adjusted(6 * m_scale, h / 2 + 2, -6 * m_scale, -4);
	painter->setPen(QColor(80, 80, 80));
	QFont status_font("Microsoft YaHei", qMax(6.0, 8.0 * m_scale));
	painter->setFont(status_font);
	if (m_node) {
		if (m_node->get_is_wrong())
			painter->drawText(sr, Qt::AlignLeft | Qt::AlignVCenter, QString::fromUtf8("\u26A0 \u9519\u8BEF"));
		else if (m_node->get_is_inputed())
			painter->drawText(sr, Qt::AlignLeft | Qt::AlignVCenter, QString::fromUtf8("\u2713 \u5DF2\u8F93\u5165"));
		else
			painter->drawText(sr, Qt::AlignLeft | Qt::AlignVCenter, QString::fromUtf8("\u7B49\u5F85\u8F93\u5165"));
	}
}

void NodeItem::mousePressEvent(QGraphicsSceneMouseEvent* event) {
	m_drag_start = pos();
	if (scene()) {
		for (QGraphicsItem* item : scene()->items()) {
			ConnectionItem* c = dynamic_cast<ConnectionItem*>(item);
			if (c && (c->from_item() == this || c->to_item() == this))
				c->set_dashed(true);
		}
	}
	QGraphicsRectItem::mousePressEvent(event);
	// 确保不可移动模式下事件仍被接受，mouseReleaseEvent 才能触发
	event->accept();
}

void NodeItem::mouseReleaseEvent(QGraphicsSceneMouseEvent* event) {
	QGraphicsRectItem::mouseReleaseEvent(event);
	if (scene()) {
		for (QGraphicsItem* item : scene()->items()) {
			ConnectionItem* c = dynamic_cast<ConnectionItem*>(item);
			if (c && (c->from_item() == this || c->to_item() == this))
				c->set_dashed(false);
		}
	}
	// 判定为点击（未显著拖拽），延迟执行以区分双击
	if ((pos() - m_drag_start).manhattanLength() < 5 && m_click_cb) {
		m_click_suppressed = false;
		QTimer::singleShot(200, [this]() {
			if (!m_click_suppressed && m_click_cb)
				m_click_cb(m_node);
		});
	}
}

void NodeItem::mouseDoubleClickEvent(QGraphicsSceneMouseEvent* event) {
	m_click_suppressed = true;  // 抑制单击
	if (!has_output()) { QGraphicsRectItem::mouseDoubleClickEvent(event); return; }

	NodeScene* ns = dynamic_cast<NodeScene*>(scene());
	if (ns) ns->begin_connection(this);
}

void NodeItem::set_highlighted(bool h) {
	if (m_highlighted == h) return;
	m_highlighted = h;
	update_style();
}

QVariant NodeItem::itemChange(GraphicsItemChange change, const QVariant& value) {
	if (change == ItemPositionHasChanged) {
		if (m_node && scene())
			m_node->set_canvas_pos(static_cast<int>(pos().x()), static_cast<int>(pos().y()));
		if (scene()) {
			for (QGraphicsItem* item : scene()->items()) {
				ConnectionItem* c = dynamic_cast<ConnectionItem*>(item);
				if (c && (c->from_item() == this || c->to_item() == this))
					c->update_path();
			}
		}
	}
	return QGraphicsRectItem::itemChange(change, value);
}

// =========================== ConnectionItem ===========================

ConnectionItem::ConnectionItem(NodeItem* from, NodeItem* to, qreal scale, QGraphicsItem* parent)
	: QGraphicsPathItem(parent), m_from(from), m_to(to), m_scale(scale), m_line_color(100, 100, 200)
{
	setPen(QPen(m_line_color, 2 * m_scale));
	setZValue(-1);
	// 初始 path 保证 boundingRect() 非空，避免 Qt 空间索引处理空矩形崩溃
	update_path();
}

void ConnectionItem::set_line_color(const QColor& color) {
	m_line_color = color;
	setPen(QPen(m_line_color, 2 * m_scale));
}

void ConnectionItem::set_straight_mode(bool straight) {
	m_straight = straight;
	update_path();
}

void ConnectionItem::set_dashed(bool dashed) {
	m_is_dashed = dashed;
	if (dashed) {
		QPen p(m_line_color, 2 * m_scale);
		p.setStyle(Qt::DashLine);
		setPen(p);
	} else {
		setPen(QPen(m_line_color, 2 * m_scale));
	}
}

void ConnectionItem::update_path() {
	if (!m_from || !m_to) return;
	QPointF p1 = m_from->output_point();
	QPointF p2 = m_to->input_point();

	QPainterPath path;
	path.moveTo(p1);

	if (m_straight) {
		qreal mid_x = (p1.x() + p2.x()) / 2.0;
		qreal mid_y = (p1.y() + p2.y()) / 2.0;
		path.lineTo(QPointF(mid_x, p1.y()));
		path.lineTo(QPointF(mid_x, p2.y()));
		path.lineTo(p2);
	} else {
		qreal dx = qMax(qAbs(p2.x() - p1.x()) * 0.5, 50.0 * m_scale);
		path.cubicTo(p1 + QPointF(dx, 0), p2 - QPointF(dx, 0), p2);
	}

	setPath(path);
}

QRectF ConnectionItem::boundingRect() const {
	QRectF r = QGraphicsPathItem::boundingRect();
	// Qt BSP 树要求矩形有效（宽>0 且 高>0），水平连接线 path 高度为 0 会导致崩溃
	if (r.width() <= 0) r.setWidth(1.0);
	if (r.height() <= 0) r.setHeight(1.0);
	return r;
}

void ConnectionItem::paint(QPainter* painter, const QStyleOptionGraphicsItem*, QWidget*) {
	painter->setRenderHint(QPainter::Antialiasing);
	painter->setPen(pen());
	painter->setBrush(Qt::NoBrush);
	painter->drawPath(path());

	if (!m_to) return;
	QPainterPath curve = path();
	QPointF end = m_to->input_point();
	qreal t = 0.98;
	QPointF ap = curve.pointAtPercent(t);
	QPointF ad = curve.pointAtPercent(t + 0.01) - ap;
	qreal len = qSqrt(ad.x() * ad.x() + ad.y() * ad.y());
	if (len < 0.1) return;
	ad /= len;

	qreal arrow_sz = 5 * m_scale;
	QPointF n(-ad.y(), ad.x());
	QPolygonF arrow;
	arrow << end << (end - ad * arrow_sz + n * arrow_sz * 1.2)
	      << (end - ad * arrow_sz - n * arrow_sz * 1.2);
	painter->setBrush(m_line_color);
	painter->setPen(Qt::NoPen);
	painter->drawPolygon(arrow);
}

void ConnectionItem::mouseDoubleClickEvent(QGraphicsSceneMouseEvent*) {
	if (!m_from || !m_to) return;
	NodeScene* ns = dynamic_cast<NodeScene*>(scene());
	if (!ns) return;
	node* from_node = m_from->get_node();
	node* to_node   = m_to->get_node();
	ns->disconnect_nodes(from_node, to_node);
}

QPainterPath ConnectionItem::shape() const {
	QPainterPathStroker stroker;
	stroker.setWidth(12);
	return stroker.createStroke(path());
}
