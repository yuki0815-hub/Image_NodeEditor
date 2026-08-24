#pragma once
#include <QGraphicsView>
#include <QGraphicsScene>
#include <unordered_map>
#include <vector>
#include "canvas_items.h"

class flow_manager;

// 场景 —— 管理所有图形项，从 flow_manager 同步数据
class NodeScene : public QGraphicsScene {
	Q_OBJECT
public:
	explicit NodeScene(QObject* parent = nullptr);

	void rebuild(flow_manager* mgr);
	void exec_rebuild(flow_manager* mgr, int canvas_width);
	void refresh_styles();

	NodeItem* find_item(const std::string& node_id);

signals:
	void nodeClicked(node* n);

public:
	void begin_connection(NodeItem* from);
	void update_wire(QPointF scene_pos);
	void end_connection(QPointF scene_pos);
	void cancel_connection();
	bool is_connecting() const { return m_is_connecting; }
	void suppress_next_release() { m_suppress_next_release = true; }
	bool consume_suppress_release() { if (m_suppress_next_release) { m_suppress_next_release = false; return true; } return false; }
	void disconnect_nodes(node* from_node, node* to_node);

private:
	void build_connections(flow_manager* mgr);
	void auto_layout(flow_manager* mgr);

	std::unordered_map<std::string, NodeItem*> m_items;
	std::vector<ConnectionItem*> m_connections;
	qreal m_scale = 1.0;

	// 连线交互状态
	flow_manager* m_mgr = nullptr;
	bool m_is_connecting = false;
	bool m_suppress_next_release = false;
	NodeItem* m_connection_from = nullptr;
	QGraphicsLineItem* m_wire = nullptr;
};

// 视图 —— 网格背景 + 滚轮缩放
class NodeCanvas : public QGraphicsView {
	Q_OBJECT
public:
	explicit NodeCanvas(QWidget* parent = nullptr);
	NodeScene* node_scene() const { return m_scene; }

	void set_exec_mode(bool exec = true) { m_is_exec = exec; }

protected:
	void wheelEvent(QWheelEvent* event) override;
	void drawBackground(QPainter* painter, const QRectF& rect) override;
	void mouseMoveEvent(QMouseEvent* event) override;
	void mouseReleaseEvent(QMouseEvent* event) override;
	void keyPressEvent(QKeyEvent* event) override;

private:
	NodeScene* m_scene;
	bool m_is_exec = false;
};
