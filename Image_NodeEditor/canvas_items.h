#pragma once
#include <QGraphicsRectItem>
#include <QGraphicsPathItem>
#include <QPainter>
#include <QPen>
#include <QFont>
#include <QColor>
#include <QtGlobal>
#include <string>
#include <functional>
#include "node.h"

// 节点图形项 —— 纯绘制，无交互
class NodeItem : public QGraphicsRectItem {
public:
	NodeItem(node* n, qreal scale = 1.0, QGraphicsItem* parent = nullptr);

	node* get_node() { return m_node; }
	void update_style();

	void set_click_callback(std::function<void(node*)> cb) { m_click_cb = std::move(cb); }
	void set_highlighted(bool h);

	// 端口存在性
	bool has_input()  const;
	bool has_output() const;

	// 连接端点（场景坐标）
	QPointF input_point()  const;
	QPointF output_point() const;

	// 从 node_id 提取类型名
	static std::string extract_type(const std::string& node_id);
	// 类型对应颜色
	static QColor type_color(const std::string& type);
	// 类型对应中文名
	static QString type_name(const std::string& type);

	qreal get_scale() const { return m_scale; }

	QRectF boundingRect() const override;

protected:
	void paint(QPainter* painter, const QStyleOptionGraphicsItem* option, QWidget* widget) override;
	void mousePressEvent(QGraphicsSceneMouseEvent* event) override;
	void mouseReleaseEvent(QGraphicsSceneMouseEvent* event) override;
	void mouseDoubleClickEvent(QGraphicsSceneMouseEvent* event) override;
	QVariant itemChange(GraphicsItemChange change, const QVariant& value) override;

private:
	node* m_node;
	std::string m_type;
	qreal m_scale;
	QPointF m_drag_start;
	std::function<void(node*)> m_click_cb;
	bool m_highlighted = false;
	bool m_click_suppressed = false;

	static inline constexpr qreal W = 140;
	static inline constexpr qreal H = 60;
	static inline constexpr qreal R = 8;
};

// 连接线图形项 —— 纯绘制，无交互
class ConnectionItem : public QGraphicsPathItem {
public:
	ConnectionItem(NodeItem* from, NodeItem* to, qreal scale = 1.0, QGraphicsItem* parent = nullptr);

	void update_path();
	void set_line_color(const QColor& color);
	void set_straight_mode(bool straight = true);
	void set_dashed(bool dashed = true);

	NodeItem* from_item() const { return m_from; }
	NodeItem* to_item()   const { return m_to; }

	QRectF boundingRect() const override;

protected:
	void paint(QPainter* painter, const QStyleOptionGraphicsItem* option, QWidget* widget) override;
	void mouseDoubleClickEvent(QGraphicsSceneMouseEvent* event) override;
	QPainterPath shape() const override;

private:
	NodeItem* m_from;
	NodeItem* m_to;
	qreal m_scale;
	QColor m_line_color;
	bool m_straight = false;
	bool m_is_dashed = false;
};
