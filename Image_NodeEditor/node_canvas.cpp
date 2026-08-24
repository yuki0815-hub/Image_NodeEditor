#include "node_canvas.h"
#include "flow_manager.h"
#include <QWheelEvent>
#include <QMouseEvent>
#include <QKeyEvent>
#include <cmath>

// =========================== NodeScene ===========================

NodeScene::NodeScene(QObject* parent)
	: QGraphicsScene(parent)
{
	setSceneRect(-5000, -5000, 10000, 10000);
}

void NodeScene::rebuild(flow_manager* mgr) {
	// 清除旧项
	for (auto* c : m_connections) { removeItem(c); delete c; }
	m_connections.clear();
	for (auto& p : m_items) { removeItem(p.second); delete p.second; }
	m_items.clear();

	if (!mgr) return;

	m_mgr = mgr;

	// 标记有工作流归属的节点
	for (int i = 0; i < mgr->get_node_num(); i++) {
		node* n = mgr->get_node(i);
		if (n) n->set_has_workflow(false);
	}
	int total_in_flow = 0;
	for (int i = 0; i < mgr->get_flow_num(); i++) {
		workflow* wf = mgr->get_flow(i);
		if (!wf) continue;
		for (int j = 0; j < wf->get_len_flow(); j++) {
			node* n = wf->return_flow_node(j);
			if (!n) continue;
			if (!n->get_has_workflow()) total_in_flow++;
			n->set_has_workflow(true);
		}
	}

	// 计算动态缩放：节点越多越小
	m_scale = qMax(0.35, 1.0 / std::sqrt(total_in_flow / 8.0));

	// 只绘制有工作流归属的节点
	for (int i = 0; i < mgr->get_node_num(); i++) {
		node* n = mgr->get_node(i);
		if (!n || !n->get_has_workflow()) continue;
		auto* item = new NodeItem(n, m_scale);
		addItem(item);
		m_items[n->get_node_id()] = item;
		item->set_click_callback([this](node* nd) { emit nodeClicked(nd); });
	}

	auto_layout(mgr);
	build_connections(mgr);
}

void NodeScene::refresh_styles() {
	for (auto& p : m_items)
		p.second->update_style();
}

NodeItem* NodeScene::find_item(const std::string& node_id) {
	auto it = m_items.find(node_id);
	return (it != m_items.end()) ? it->second : nullptr;
}

void NodeScene::build_connections(flow_manager* mgr) {
	if (!mgr) return;
	for (int i = 0; i < mgr->get_flow_num(); i++) {
		workflow* wf = mgr->get_flow(i);
		if (!wf || wf->get_len_flow() < 2) continue;
		for (int j = 0; j < wf->get_len_flow() - 1; j++) {
			node* a = wf->return_flow_node(j);
			node* b = wf->return_flow_node(j + 1);
			NodeItem* ia = find_item(a->get_node_id());
			NodeItem* ib = find_item(b->get_node_id());
			if (ia && ib) {
				auto* c = new ConnectionItem(ia, ib, m_scale);
				addItem(c);
				c->update_path();
				m_connections.push_back(c);
			}
		}
	}
}

void NodeScene::auto_layout(flow_manager* mgr) {
	const int COLS = 5;
	const int H_GAP = static_cast<int>(200 * m_scale);
	const int V_GAP = static_cast<int>(120 * m_scale);
	const int X0 = static_cast<int>(20 * m_scale);
	const int Y0 = static_cast<int>(20 * m_scale);

	// 工作流内节点横向排列
	for (int i = 0; i < mgr->get_flow_num(); i++) {
		workflow* wf = mgr->get_flow(i);
		if (!wf) continue;
		qreal base_x = X0 + (i % COLS) * H_GAP;
		qreal base_y = Y0 + (i / COLS) * V_GAP;
		for (int j = 0; j < wf->get_len_flow(); j++) {
			node* n = wf->return_flow_node(j);
			NodeItem* item = find_item(n->get_node_id());
			if (!item) continue;
			if (n->get_canvas_x() == 0 && n->get_canvas_y() == 0) {
				n->set_canvas_pos(static_cast<int>(base_x + j * H_GAP), static_cast<int>(base_y));
			}
			item->setPos(n->get_canvas_x(), n->get_canvas_y());
		}
	}
}

void NodeScene::exec_rebuild(flow_manager* mgr, int canvas_width) {
	// 执行画布是纯展示场景，直接清空全部图元，避免 separator 等未追踪项残留
	clear();
	m_connections.clear();
	m_items.clear();

	if (!mgr) return;

	static constexpr qreal W = 140.0;
	const QColor COLOR_OK(0x64, 0x64, 0xC8);
	const QColor COLOR_ERR(0xDC, 0x32, 0x32);
	const int V_GAP = 100;
	const int Y_TOP = 40;

	// 画布未显示时尺寸不可靠，设置合理下限
	if (canvas_width <= 100) canvas_width = 800;

	// 统计工作流总数（含 JSON）
	flow_manager* json_mgr = mgr->get_json_loaded();

	// 找到最长工作流
	int max_len = 0;
	for (int i = 0; i < mgr->get_flow_num(); i++) {
		workflow* wf = mgr->get_flow(i);
		if (wf && wf->get_len_flow() > max_len) max_len = wf->get_len_flow();
	}
	if (json_mgr) {
		for (int i = 0; i < json_mgr->get_flow_num(); i++) {
			workflow* wf = json_mgr->get_flow(i);
			if (wf && wf->get_len_flow() > max_len) max_len = wf->get_len_flow();
		}
	}
	if (max_len < 1) return;

	qreal segment_w, exec_scale;
	if (max_len == 1) {
		exec_scale = 1.0;
		segment_w = W + 60.0;
	} else {
		// 用 max_len 而非 max_len-1，确保所有节点都在画布范围内
		segment_w = static_cast<qreal>(canvas_width) / max_len;
		exec_scale = qMax(0.15, qMin(1.0, segment_w / (W + 60.0)));
	}

	// 绘制单组工作流的辅助 lambda
	auto draw_flows = [&](flow_manager* fm, int& cur_y) {
		for (int i = 0; i < fm->get_flow_num(); i++) {
			workflow* wf = fm->get_flow(i);
			if (!wf || wf->get_len_flow() < 1) continue;

			int N = wf->get_len_flow();
			bool wf_err = false;
			for (int j = 0; j < N; j++) {
				node* nd = wf->return_flow_node(j);
				if (nd && nd->get_is_wrong()) {
					wf_err = true;
					break;
				}
			}

			std::vector<NodeItem*> row_items;
			for (int j = 0; j < N; j++) {
				node* nd = wf->return_flow_node(j);
				if (!nd) continue;
				auto* item = new NodeItem(nd, exec_scale);
				// 执行界面节点只允许单击打开内部界面，禁止拖动
				item->setFlag(QGraphicsItem::ItemIsMovable, false);
				qreal x;
				if (N == 1)
					x = 20.0;
				else
					x = 20.0 + j * segment_w;
				item->setPos(x, cur_y);
				addItem(item);
				m_items[nd->get_node_id()] = item;
				row_items.push_back(item);
				item->set_click_callback([this](node* nd) { emit nodeClicked(nd); });
			}

			// 多节点才画连线；addItem 后再 update_path，确保场景索引正确注册
			for (size_t j = 0; j + 1 < row_items.size(); j++) {
				auto* conn = new ConnectionItem(row_items[j], row_items[j + 1], exec_scale);
				conn->set_line_color(wf_err ? COLOR_ERR : COLOR_OK);
				addItem(conn);
				conn->set_straight_mode(true);  // 内部调用 update_path，此时已在场景中
				m_connections.push_back(conn);
			}

			cur_y += static_cast<int>(60.0 * exec_scale) + V_GAP;
		}
	};

	int cur_y = Y_TOP;
	draw_flows(mgr, cur_y);

	// JSON 工作流分隔 + 绘制
	if (json_mgr && json_mgr->get_flow_num() > 0) {
		cur_y += 10;
		auto* separator = new QGraphicsTextItem(QString::fromUtf8("\u2500\u2500 JSON \u5DE5\u4F5C\u6D41\u52A0\u8F7D \u2500\u2500"));
		separator->setDefaultTextColor(QColor(0x66, 0x66, 0x88));
		QFont f; f.setPixelSize(qMax(10, static_cast<int>(14 * exec_scale))); f.setBold(true);
		separator->setFont(f);
		separator->setPos((canvas_width - separator->boundingRect().width()) / 2.0, cur_y);
		addItem(separator);
		cur_y += static_cast<int>(30 * exec_scale) + 10;
		draw_flows(json_mgr, cur_y);
	}

	// 将场景范围设为从(0,0)开始的实际内容区域，使视图自然从左上角显示
	qreal content_w = 20 + (max_len - 1) * segment_w + W * exec_scale + 20;
	qreal total_w = qMax(static_cast<qreal>(canvas_width), content_w);
	qreal total_h = cur_y + 60;
	setSceneRect(0, 0, total_w, total_h);

	// 强制完整刷新场景索引
	QGraphicsScene::update();
}

// =========================== 连线交互状态机 ===========================

void NodeScene::begin_connection(NodeItem* from) {
	if (!m_mgr || m_is_connecting || !from) return;

	m_connection_from = from;
	m_is_connecting = true;
	m_suppress_next_release = true;  // 抑制紧随的 mouseReleaseEvent

	// 尾节点高亮
	if (m_mgr->is_tail_node(from->get_node()))
		from->set_highlighted(true);

	// 创建临时引导线
	QPointF start = from->output_point();
	m_wire = new QGraphicsLineItem(QLineF(start, start));
	m_wire->setPen(QPen(QColor(100, 100, 200), 2, Qt::DashLine));
	m_wire->setZValue(10);
	addItem(m_wire);
}

void NodeScene::update_wire(QPointF scene_pos) {
	if (!m_wire) return;
	m_wire->setLine(QLineF(m_connection_from->output_point(), scene_pos));
}

void NodeScene::end_connection(QPointF scene_pos) {
	if (!m_is_connecting || !m_connection_from) { cancel_connection(); return; }

	// 寻找目标节点（输入端口命中检测）
	qreal pr = 10 * m_scale;
	NodeItem* target = nullptr;
	for (const auto& p : m_items) {
		NodeItem* item = p.second;
		if (item == m_connection_from) continue;
		if (!item->has_input()) continue;
		if ((scene_pos - item->input_point()).manhattanLength() < pr) {
			target = item;
			break;
		}
	}

	if (target) {
		node* from_node = m_connection_from->get_node();
		node* to_node   = target->get_node();

		if (m_mgr->is_tail_node(from_node))
			m_mgr->connect_node_lengthen(from_node, to_node);
		else
			m_mgr->connect_node_branch(from_node, to_node);

		rebuild(m_mgr);

		// 清理连线状态（m_connection_from 已被 rebuild 销毁，不能通过 cancel_connection 访问）
		if (m_wire) { removeItem(m_wire); delete m_wire; m_wire = nullptr; }
		m_connection_from = nullptr;
		m_is_connecting = false;
	} else {
		cancel_connection();
	}
}

void NodeScene::cancel_connection() {
	if (m_wire) { removeItem(m_wire); delete m_wire; m_wire = nullptr; }
	if (m_connection_from) {
		m_connection_from->set_highlighted(false);
		m_connection_from = nullptr;
	}
	m_is_connecting = false;
}

void NodeScene::disconnect_nodes(node* from_node, node* to_node) {
	if (!m_mgr || !from_node || !to_node) return;
	m_mgr->disconnect_node(from_node, to_node);
	rebuild(m_mgr);
}

// =========================== NodeCanvas ===========================

NodeCanvas::NodeCanvas(QWidget* parent)
	: QGraphicsView(parent)
{
	m_scene = new NodeScene(this);
	setScene(m_scene);

	setRenderHint(QPainter::Antialiasing);
	setViewportUpdateMode(QGraphicsView::FullViewportUpdate);
	setTransformationAnchor(QGraphicsView::AnchorUnderMouse);
	setDragMode(QGraphicsView::NoDrag);

	// 禁用视口自动填充白色背景，交由 drawBackground 统一绘制
	viewport()->setAutoFillBackground(false);

	// 只限制最小宽度，高度由父布局决定
	setMinimumSize(100, 0);
}

void NodeCanvas::wheelEvent(QWheelEvent* event) {
	if (m_is_exec) {
		// 执行模式：仅垂直滚动，无缩放
		QGraphicsView::wheelEvent(event);
		return;
	}
	const double factor = 1.15;
	if (event->angleDelta().y() > 0)
		scale(factor, factor);
	else
		scale(1.0 / factor, 1.0 / factor);
	event->accept();
}

void NodeCanvas::drawBackground(QPainter* painter, const QRectF& rect) {
	if (m_is_exec) {
		painter->fillRect(rect, QColor(0x2b, 0x2b, 0x3c));
		return;
	}
	// 编辑模式：浅灰色背景 + 网格
	painter->fillRect(rect, QColor(200, 200, 200));
	painter->setPen(QPen(QColor(210, 210, 215), 1));
	const int gs = 30;
	qreal L = std::floor(rect.left() / gs) * gs;
	qreal T = std::floor(rect.top() / gs) * gs;
	for (qreal x = L; x < rect.right(); x += gs)
		painter->drawLine(QPointF(x, rect.top()), QPointF(x, rect.bottom()));
	for (qreal y = T; y < rect.bottom(); y += gs)
		painter->drawLine(QPointF(rect.left(), y), QPointF(rect.right(), y));
}

void NodeCanvas::mouseMoveEvent(QMouseEvent* event) {
	if (!m_is_exec && m_scene->is_connecting())
		m_scene->update_wire(mapToScene(event->pos()));
	QGraphicsView::mouseMoveEvent(event);
}

void NodeCanvas::mouseReleaseEvent(QMouseEvent* event) {
	if (!m_is_exec && m_scene->is_connecting()) {
		if (m_scene->consume_suppress_release()) return;  // 双击启动连线，跳过本次释放
		m_scene->end_connection(mapToScene(event->pos()));
		return;
	}
	QGraphicsView::mouseReleaseEvent(event);
}

void NodeCanvas::keyPressEvent(QKeyEvent* event) {
	if (event->key() == Qt::Key_Escape && m_scene->is_connecting()) {
		m_scene->cancel_connection();
		return;
	}
	QGraphicsView::keyPressEvent(event);
}
