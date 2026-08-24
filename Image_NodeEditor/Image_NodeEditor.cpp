#include "Image_NodeEditor.h"
#include "image_io_utils.h"
#include "nodefactory.h"
#include <QHBoxLayout>
#include <QVBoxLayout>
#include <QLabel>
#include <QSplitter>
#include <QGroupBox>
#include <QTextBrowser>
#include <QSlider>
#include <QDial>
#include <QFileDialog>
#include <QMessageBox>

// =========================== 构造与初始化 ===========================
Image_NodeEditor::Image_NodeEditor(QWidget* parent)
	: QMainWindow(parent)
{
	ui.setupUi(this);
	// 隐藏 .ui 生成的空工具栏和状态栏，避免占据空间
	ui.mainToolBar->hide();
	ui.statusBar->hide();
	m_mgr = new flow_manager();
	setup_ui();
}

Image_NodeEditor::~Image_NodeEditor()
{
	delete m_mgr;
}

void Image_NodeEditor::setup_ui() {
	// === 左侧：节点栏（按类别分组） ===
	m_node_list = new QListWidget();
	m_node_list->setFixedWidth(160);
	m_node_list->setVerticalScrollBarPolicy(Qt::ScrollBarAsNeeded);
	m_node_list->setStyleSheet("QListWidget { background-color: #1E1E2E; } QListWidget::item { padding: 6px 4px; }");

	// 类别定义：类别名 -> (颜色, 节点列表)
	struct CategoryDef {
		const char* name;
		QColor color;
		std::vector<std::pair<const char*, const char*>> nodes; // {type, chinese_name}
	};
	CategoryDef categories[] = {
		{"\u8F93\u5165\u8F93\u51FA\u7C7B", QColor(0xD4, 0xA5, 0x74), {
			{"imageread", "\u8BFB\u56FE"}, {"imagederive", "\u5BFC\u51FA"}, {"show_image", "\u663E\u793A"}
		}},
		{"几何变换类", QColor(0x46, 0x82, 0xB4), {
			{"zoom", "缩放"}, {"spin", "旋转"}, {"tailor", "裁剪"}, {"autosize", "尺寸调整"}
		}},
		{"\u6EE4\u6CE2\u7C7B", QColor(0x20, 0xB2, 0xAA), {
			{"slur", "\u6A21\u7CCA"}, {"sharpen", "\u9510\u5316"}
		}},
		{"\u8272\u5F69\u7C7B", QColor(0x93, 0x70, 0xDB), {
			{"bright", "\u4EAE\u5EA6\u8C03\u6574"}, {"hue", "\u8272\u76F8\u8C03\u6574"},
			{"gray", "\u7070\u5EA6\u5316"}, {"opposition", "\u53CD\u76F8"}
		}},
		{"\u7279\u5F81\u63D0\u53D6\u7C7B", QColor(0x8B, 0x00, 0x00), {
			{"edge", "\u8FB9\u7F18\u52A0\u5F3A"}
		}},
		{"\u5F62\u6001\u5B66\u7C7B", QColor(0x22, 0x8B, 0x22), {
			{"morphology", "\u81A8\u80C0/\u8150\u8680"}
		}},
		{"\u5408\u6210\u7C7B", QColor(0x41, 0x69, 0xE1), {
			{"mask", "\u8499\u7248\u6DF7\u5408"}
		}}
	};

	for (const auto& cat : categories) {
		// 添加类别标题
		QListWidgetItem* header = new QListWidgetItem(QString::fromUtf8(cat.name));
		header->setFlags(Qt::NoItemFlags); // 不可点击
		QFont header_font = header->font();
		header_font.setBold(true);
		header->setFont(header_font);
		header->setForeground(cat.color);
		m_node_list->addItem(header);

		// 添加该类别下的节点
		for (const auto& node : cat.nodes) {
			QListWidgetItem* item = new QListWidgetItem(QString::fromUtf8(node.second));
			item->setData(Qt::UserRole, QString::fromLatin1(node.first));
			item->setForeground(cat.color);
			QFont item_font = item->font();
			item_font.setBold(true);
			item->setFont(item_font);
			m_node_list->addItem(item);
		}
	}

	connect(m_node_list, &QListWidget::itemClicked, this, &Image_NodeEditor::on_node_list_clicked);

	// === 中间：画布 ===
	m_canvas = new NodeCanvas();

	connect(m_canvas->node_scene(), &NodeScene::nodeClicked, this, &Image_NodeEditor::update_detail_panel);

	// === 右侧：按钮 ===
	QWidget* right_panel = new QWidget();
	right_panel->setFixedWidth(180);
	right_panel->setStyleSheet("background-color: #1E1E2E;");
	QVBoxLayout* btn_layout = new QVBoxLayout(right_panel);
	btn_layout->setSpacing(28);
	btn_layout->setContentsMargins(8, 8, 8, 8);

	QPushButton* btn_view = new QPushButton(QString::fromUtf8("\u67E5\u770B\u5F53\u524D\u5DE5\u4F5C\u6D41")); btn_view->setMinimumHeight(48);
	QPushButton* btn_save = new QPushButton(QString::fromUtf8("\u5C06\u5DE5\u4F5C\u6D41\u4FDD\u5B58\u4E3AJSON")); btn_save->setMinimumHeight(48);
	QPushButton* btn_clear_all = new QPushButton(QString::fromUtf8("\u6E05\u7A7A\u6240\u6709\u5DE5\u4F5C\u6D41")); btn_clear_all->setMinimumHeight(48);
	QPushButton* btn_clear_json = new QPushButton(QString::fromUtf8("\u6E05\u7A7A\u8282\u70B9\u5BFC\u5165\u7684\u5DE5\u4F5C\u6D41")); btn_clear_json->setMinimumHeight(48);
	QPushButton* btn_load = new QPushButton(QString::fromUtf8("\u4ECEJSON\u52A0\u8F7D\u5DE5\u4F5C\u6D41")); btn_load->setMinimumHeight(48);

	// 设置按钮样式：深蓝色背景、白色文字、加粗
	QString btn_style = "QPushButton { background-color: #0D47A1; color: white; border: none; border-radius: 4px; font-weight: bold; } "
	                    "QPushButton:hover { background-color: #1565C0; } "
	                    "QPushButton:pressed { background-color: #0A3A7A; }";
	btn_view->setStyleSheet(btn_style);
	btn_save->setStyleSheet(btn_style);
	btn_clear_all->setStyleSheet(btn_style);
	btn_clear_json->setStyleSheet(btn_style);
	btn_load->setStyleSheet(btn_style);

	connect(btn_view,      &QPushButton::clicked, this, &Image_NodeEditor::on_view_workflows);
	connect(btn_save,      &QPushButton::clicked, this, &Image_NodeEditor::on_save_json);
	connect(btn_clear_all, &QPushButton::clicked, this, &Image_NodeEditor::on_clear_all);
	connect(btn_clear_json,&QPushButton::clicked, this, &Image_NodeEditor::on_clear_json);
	connect(btn_load,      &QPushButton::clicked, this, &Image_NodeEditor::on_load_json);

	btn_layout->addWidget(btn_view);
	btn_layout->addWidget(btn_save);
	btn_layout->addWidget(btn_clear_all);
	btn_layout->addWidget(btn_clear_json);
	btn_layout->addWidget(btn_load);
	btn_layout->addStretch();

	// === 主布局（编辑器页） ===
	QHBoxLayout* main_layout = new QHBoxLayout();
	main_layout->setContentsMargins(0, 0, 0, 0);
	main_layout->setSpacing(0);
	main_layout->addWidget(m_node_list);
	main_layout->addWidget(m_canvas, 1);
	main_layout->addWidget(right_panel);

	QWidget* editor_page = new QWidget();
	editor_page->setLayout(main_layout);

	// === QStackedWidget：编辑器页(index 0) + 执行页(index 1) ===
	m_stack = new QStackedWidget();
	m_stack->addWidget(editor_page);

	setup_exec_page();

	m_stack->setCurrentIndex(0);  // 默认显示编辑器
	setCentralWidget(m_stack);

	resize(1280, 800);

	// === 节点详情独立窗口 ===
	m_detail_win = new QWidget(nullptr, Qt::Window);
	m_detail_win->setWindowTitle(QString::fromUtf8("\u8282\u70B9\u8BE6\u60C5"));
	m_detail_win->resize(600, 350);
	// 设置全局加粗字体样式
	m_detail_win->setStyleSheet("QWidget { font-weight: bold; } QGroupBox { font-weight: bold; } QPushButton { font-weight: bold; } QLabel { font-weight: bold; }");

	QHBoxLayout* detail_main = new QHBoxLayout(m_detail_win);
	detail_main->setContentsMargins(8, 8, 8, 8);
	detail_main->setSpacing(8);

	// 左侧：功能说明
	QGroupBox* desc_group = new QGroupBox(QString::fromUtf8("\u529F\u80FD\u8BF4\u660E"));
	QVBoxLayout* desc_layout = new QVBoxLayout(desc_group);
	m_desc_browser = new QTextBrowser();
	m_desc_browser->setReadOnly(true);
	m_desc_browser->setMinimumWidth(200);
	m_desc_browser->setPlaceholderText(QString::fromUtf8("\u70B9\u51FB\u8282\u70B9\u67E5\u770B\u8BE6\u7EC6\u4FE1\u606F"));
	// QTextBrowser 字体加粗
	QFont desc_font = m_desc_browser->font();
	desc_font.setBold(true);
	m_desc_browser->setFont(desc_font);
	desc_layout->addWidget(m_desc_browser);

	// 右侧：参数设置 + 按钮
	QWidget* right_side = new QWidget();
	QVBoxLayout* right_layout = new QVBoxLayout(right_side);
	right_layout->setContentsMargins(0, 0, 0, 0);

	QGroupBox* param_group = new QGroupBox(QString::fromUtf8("\u53C2\u6570\u8BBE\u7F6E"));
	m_param_layout = new QVBoxLayout(param_group);

	// 按钮行
	QHBoxLayout* btn_row = new QHBoxLayout();
	btn_row->addStretch();
	m_btn_preview = new QPushButton(QString::fromUtf8("\u9884\u89C8\u8282\u70B9"));
	m_btn_preview->setMinimumHeight(40);
	m_btn_delete = new QPushButton(QString::fromUtf8("\u5220\u9664\u8282\u70B9"));
	m_btn_delete->setMinimumHeight(40);
	btn_row->addWidget(m_btn_preview);
	btn_row->addWidget(m_btn_delete);

	connect(m_btn_preview, &QPushButton::clicked, [this]() {
		if (!m_current_node || !m_mgr) return;
		m_mgr->preview_node(m_current_node);
	});
	connect(m_btn_delete, &QPushButton::clicked, [this]() {
		if (!m_current_node || !m_mgr) return;
		m_mgr->delete_node(m_current_node);
		m_canvas->node_scene()->rebuild(m_mgr);
		m_detail_win->close();
		m_current_node = nullptr;
	});

	right_layout->addWidget(param_group, 1);
	right_layout->addLayout(btn_row);

	detail_main->addWidget(desc_group, 2);
	detail_main->addWidget(right_side, 3);
}

// =========================== 详情面板 ===========================

void Image_NodeEditor::clear_param_area() {
	// 递归遍历参数区布局：Qt 的父子关系会随父对象一起销毁，
	// 这里只递归取出所有嵌套子布局和子控件，然后统一用 deleteLater() 安全销毁，
	// 避免在事件循环中同步 delete 已参与父子关系的 QWidget 导致崩溃
	if (!m_param_layout) return;
	std::function<void(QLayout*)> recursive = [&](QLayout* L) {
		if (!L) return;
		while (QLayoutItem* item = L->takeAt(0)) {
			if (QWidget* w = item->widget()) {
				w->deleteLater();
			} else if (QLayout* sub = item->layout()) {
				recursive(sub);
				sub->deleteLater();
			}
			delete item;
		}
	};
	recursive(m_param_layout);
}

void Image_NodeEditor::update_detail_panel(node* n) {
	if (!n || !m_detail_win) return;

	m_current_node = n;

	// 更新说明文本
	m_desc_browser->setText(QString::fromStdString(n->get_description()));

	// 清除旧参数控件
	clear_param_area();

	// 判断节点类型
	std::string type = NodeItem::extract_type(n->get_node_id());
	if (type == "mask" || type == "gray" || type == "opposition" || type == "show_image") {
		QLabel* label = new QLabel(QString::fromUtf8("\u8BE5\u8282\u70B9\u65E0\u9700\u53C2\u6570\u8BBE\u7F6E"));
		label->setAlignment(Qt::AlignCenter);
		label->setStyleSheet("color: #888; font-size: 14px;");
		m_param_layout->addStretch();
		m_param_layout->addWidget(label);
		m_param_layout->addStretch();
	}
	else if (type == "zoom") {
		build_zoom_param_ui(n);
	}
	else if (type == "spin") {
		build_spin_param_ui(n);
	}
	else if (type == "slur") {
		build_slur_param_ui(n);
	}
	else if (type == "sharpen") {
		build_sharpen_param_ui(n);
	}
	else if (type == "bright") {
		build_bright_param_ui(n);
	}
	else if (type == "hue") {
		build_hue_param_ui(n);
	}
	else if (type == "morphology") {
		build_morphology_param_ui(n);
	}
	else if (type == "edge") {
		build_edge_param_ui(n);
	}
	else if (type == "imageread") {
		build_imageread_param_ui(n);
	}
	else if (type == "imagederive") {
		build_imagederive_param_ui(n);
	}
	else if (type == "tailor") {
		build_tailor_param_ui(n);
	}
	else if (type == "autosize") {
		build_autosize_param_ui(n);
	}

	m_detail_win->show();
}

// =========================== 各节点参数 UI ===========================

void Image_NodeEditor::build_zoom_param_ui(node* n) {
	// 解析当前参数
	double x_scale = 1.0, y_scale = 1.0;
	std::string params = n->parameter_return();
	size_t xp = params.find("x_scale: ");
	size_t comma = params.find(',');
	size_t yp = params.find("y_scale: ");
	if (xp != std::string::npos && comma != std::string::npos && yp != std::string::npos) {
		x_scale = std::stod(params.substr(xp + 9, comma - xp - 9));
		y_scale = std::stod(params.substr(yp + 9));
	}

	int x_val = static_cast<int>(x_scale * 100);
	int y_val = static_cast<int>(y_scale * 100);
	x_val = qBound(10, x_val, 500);
	y_val = qBound(10, y_val, 500);

	auto make_row = [this](const QString& label_text, int val,
	                        QSlider*& out_slider, QLabel*& out_label) {
		QHBoxLayout* row = new QHBoxLayout();
		QLabel* name_label = new QLabel(label_text);
		name_label->setFixedWidth(60);
		out_slider = new QSlider(Qt::Horizontal);
		out_slider->setRange(10, 500);
		out_slider->setValue(val);
		out_label = new QLabel(QString::number(val / 100.0, 'f', 2));
		out_label->setFixedWidth(40);
		out_label->setAlignment(Qt::AlignRight | Qt::AlignVCenter);
		row->addWidget(name_label);
		row->addWidget(out_slider, 1);
		row->addWidget(out_label);
		m_param_layout->addLayout(row);
	};

	QSlider *sx, *sy;
	QLabel *lx, *ly;
	make_row(QString::fromUtf8("\u6C34\u5E73\u7F29\u653E"), x_val, sx, lx);
	make_row(QString::fromUtf8("\u5782\u76F4\u7F29\u653E"), y_val, sy, ly);

	auto update_zoom = [n, sx, sy, lx, ly]() {
		double x = sx->value() / 100.0;
		double y = sy->value() / 100.0;
		lx->setText(QString::number(x, 'f', 2));
		ly->setText(QString::number(y, 'f', 2));
		char buf[64];
		snprintf(buf, sizeof(buf), "x_scale: %.2f, y_scale: %.2f", x, y);
		((node*)n)->load_parameter(buf);
	};
	connect(sx, &QSlider::valueChanged, update_zoom);
	connect(sy, &QSlider::valueChanged, update_zoom);

	m_param_layout->addStretch();
}

void Image_NodeEditor::build_spin_param_ui(node* n) {
	// 解析当前参数
	double angle = 0.0;
	int fill_val = 0;
	std::string params = n->parameter_return();
	size_t num_start = params.find(": ") + 2;
	size_t num_end = params.find(" ");
	if (num_start != std::string::npos && num_end != std::string::npos) {
		angle = std::stod(params.substr(num_start, num_end - num_start));
	}
	size_t lp = params.find('(', num_end);
	size_t c1 = params.find(',', lp);
	if (lp != std::string::npos && c1 != std::string::npos) {
		fill_val = std::stoi(params.substr(lp + 1, c1 - lp - 1));
	}

	// 旋转角度：圆环 QDial
	QDial* dial;
	QLabel* angle_label;
	{
		QHBoxLayout* row = new QHBoxLayout();
		QLabel* name_label = new QLabel(QString::fromUtf8("\u65CB\u8F6C\u89D2\u5EA6"));
		name_label->setFixedWidth(60);

		dial = new QDial();
		dial->setRange(0, 360);
		dial->setValue(static_cast<int>(angle));
		dial->setWrapping(true);
		dial->setNotchTarget(15.0);
		dial->setFixedSize(80, 80);

		angle_label = new QLabel(QString::number(static_cast<int>(angle)) + "\u00B0");
		angle_label->setFixedWidth(50);
		angle_label->setAlignment(Qt::AlignRight | Qt::AlignVCenter);

		row->addWidget(name_label);
		row->addWidget(dial);
		row->addWidget(angle_label);
		row->addStretch();

		m_param_layout->addLayout(row);
	}

	// 填充色：直线滑块 0–255
	QSlider* fill_slider;
	QLabel* fill_label;
	{
		QHBoxLayout* row = new QHBoxLayout();
		QLabel* name_label = new QLabel(QString::fromUtf8("\u586B\u5145\u8272"));
		name_label->setFixedWidth(60);

		fill_slider = new QSlider(Qt::Horizontal);
		fill_slider->setRange(0, 255);
		fill_slider->setValue(fill_val);

		fill_label = new QLabel(QString::number(fill_val));
		fill_label->setFixedWidth(40);
		fill_label->setAlignment(Qt::AlignRight | Qt::AlignVCenter);

		row->addWidget(name_label);
		row->addWidget(fill_slider, 1);
		row->addWidget(fill_label);

		m_param_layout->addLayout(row);
	}

	auto update_spin = [n, dial, angle_label, fill_slider, fill_label]() {
		int a = dial->value();
		int f = fill_slider->value();
		angle_label->setText(QString::number(a) + "\u00B0");
		fill_label->setText(QString::number(f));
		char buf[128];
		snprintf(buf, sizeof(buf),
			"\u65CB\u8F6C\u89D2\u5EA6: %d \u586B\u5145\u8272: (%d, %d, %d)", a, f, f, f);
		n->load_parameter(buf);
	};
	connect(dial,       &QDial::valueChanged,   update_spin);
	connect(fill_slider, &QSlider::valueChanged, update_spin);

	m_param_layout->addStretch();
}

void Image_NodeEditor::build_slur_param_ui(node* n) {
	// 解析当前参数
	int kernel_size = 3;
	std::string params = n->parameter_return();
	size_t pos = params.find(": ");
	if (pos != std::string::npos) {
		kernel_size = std::stoi(params.substr(pos + 2));
	}
	if (kernel_size < 3 || kernel_size > 9 || kernel_size % 2 == 0)
		kernel_size = 3;

	// 标题
	QLabel* title = new QLabel(QString::fromUtf8("\u5377\u79EF\u6838\u5927\u5C0F\uFF08\u5947\u6570\uFF09"));
	m_param_layout->addWidget(title);

	// 自定义标注行:  3    5    7    9
	QHBoxLayout* mark_row = new QHBoxLayout();
	mark_row->setContentsMargins(0, 0, 0, 0);
	const int marks[] = { 3, 5, 7, 9 };
	for (int m : marks) {
		QLabel* lbl = new QLabel(QString::number(m));
		lbl->setAlignment(Qt::AlignCenter);
		lbl->setStyleSheet("color: #666; font-size: 11px;");
		mark_row->addWidget(lbl);
	}
	m_param_layout->addLayout(mark_row);

	// 滑块 3–9，步长2，刻度显示
	QSlider* slider = new QSlider(Qt::Horizontal);
	slider->setRange(3, 9);
	slider->setValue(kernel_size);
	slider->setSingleStep(2);
	slider->setPageStep(2);
	slider->setTickPosition(QSlider::TicksAbove);
	slider->setTickInterval(2);
	m_param_layout->addWidget(slider);

	// 当前值
	QLabel* cur_label = new QLabel(QString::fromUtf8("\u5F53\u524D\u503C: ") + QString::number(kernel_size));
	cur_label->setStyleSheet("color: #444;");
	m_param_layout->addWidget(cur_label);

	connect(slider, &QSlider::valueChanged, [n, slider, cur_label]() {
		int val = slider->value();
		cur_label->setText(QString::fromUtf8("\u5F53\u524D\u503C: ") + QString::number(val));
		n->load_parameter("kernel size: " + std::to_string(val));
	});

	m_param_layout->addStretch();
}

void Image_NodeEditor::build_sharpen_param_ui(node* n) {
	// 解析当前参数
	double alpha = 0.0;
	std::string params = n->parameter_return();
	size_t pos = params.find(": ");
	if (pos != std::string::npos) {
		alpha = std::stod(params.substr(pos + 2));
	}
	int slider_val = static_cast<int>(alpha * 100);
	slider_val = qBound(0, slider_val, 300);

	// 一行: 标签 | 滑块 0–300 | 数值 0.00–3.00
	QHBoxLayout* row = new QHBoxLayout();

	QLabel* name_label = new QLabel(QString::fromUtf8("\u9510\u5316\u5F3A\u5EA6"));
	name_label->setFixedWidth(60);

	QSlider* slider = new QSlider(Qt::Horizontal);
	slider->setRange(0, 300);
	slider->setValue(slider_val);

	QLabel* val_label = new QLabel(QString::number(slider_val / 100.0, 'f', 2));
	val_label->setFixedWidth(40);
	val_label->setAlignment(Qt::AlignRight | Qt::AlignVCenter);

	row->addWidget(name_label);
	row->addWidget(slider, 1);
	row->addWidget(val_label);

	m_param_layout->addLayout(row);

	connect(slider, &QSlider::valueChanged, [n, slider, val_label]() {
		double val = slider->value() / 100.0;
		val_label->setText(QString::number(val, 'f', 2));
		n->load_parameter("alpha: " + std::to_string(val));
	});

	m_param_layout->addStretch();
}

void Image_NodeEditor::build_bright_param_ui(node* n) {
	// 解析当前参数
	double bright_change = 0.0;
	std::string params = n->parameter_return();
	size_t pos = params.find(": ");
	if (pos != std::string::npos) {
		bright_change = std::stod(params.substr(pos + 2));
	}
	int slider_val = static_cast<int>(bright_change);
	slider_val = qBound(-255, slider_val, 255);

	// 一行: 标签 | 滑块 -255~255 | 数值
	QHBoxLayout* row = new QHBoxLayout();

	QLabel* name_label = new QLabel(QString::fromUtf8("\u4EAE\u5EA6\u504F\u79FB"));
	name_label->setFixedWidth(60);

	QSlider* slider = new QSlider(Qt::Horizontal);
	slider->setRange(-255, 255);
	slider->setValue(slider_val);

	QLabel* val_label = new QLabel(QString::number(slider_val));
	val_label->setFixedWidth(50);
	val_label->setAlignment(Qt::AlignRight | Qt::AlignVCenter);

	row->addWidget(name_label);
	row->addWidget(slider, 1);
	row->addWidget(val_label);

	m_param_layout->addLayout(row);

	connect(slider, &QSlider::valueChanged, [n, slider, val_label]() {
		int val = slider->value();
		val_label->setText(QString::number(val));
		n->load_parameter("bright_change: " + std::to_string(val));
	});

	m_param_layout->addStretch();
}

void Image_NodeEditor::build_hue_param_ui(node* n) {
	// 解析当前参数
	double hue_angle = 0.0;
	std::string params = n->parameter_return();
	size_t pos = params.find(": ");
	if (pos != std::string::npos) {
		hue_angle = std::stod(params.substr(pos + 2));
	}
	int angle_val = static_cast<int>(hue_angle) % 360;
	if (angle_val < 0) angle_val += 360;

	// 圆环 QDial 0–360°
	QHBoxLayout* row = new QHBoxLayout();

	QLabel* name_label = new QLabel(QString::fromUtf8("\u8272\u76F8\u504F\u79FB"));
	name_label->setFixedWidth(60);

	QDial* dial = new QDial();
	dial->setRange(0, 360);
	dial->setValue(angle_val);
	dial->setWrapping(true);
	dial->setNotchTarget(15.0);
	dial->setFixedSize(80, 80);

	QLabel* val_label = new QLabel(QString::number(angle_val) + "\u00B0");
	val_label->setFixedWidth(50);
	val_label->setAlignment(Qt::AlignRight | Qt::AlignVCenter);

	row->addWidget(name_label);
	row->addWidget(dial);
	row->addWidget(val_label);
	row->addStretch();

	m_param_layout->addLayout(row);

	connect(dial, &QDial::valueChanged, [n, dial, val_label]() {
		int val = dial->value();
		val_label->setText(QString::number(val) + "\u00B0");
		n->load_parameter("hue angle: " + std::to_string(val));
	});

	m_param_layout->addStretch();
}

void Image_NodeEditor::build_morphology_param_ui(node* n) {
	// 解析当前参数: "swell,3,0" 或 "erode,5,2"
	bool is_swell = true;
	int kernel_size = 3;
	int iteration_num = 1;
	std::string params = n->parameter_return();
	size_t c1 = params.find(',');
	size_t c2 = params.find(',', c1 + 1);
	if (c1 != std::string::npos) {
		is_swell = (params.substr(0, c1) == "swell");
		if (c2 != std::string::npos) {
			kernel_size = std::stoi(params.substr(c1 + 1, c2 - c1 - 1));
			iteration_num = std::stoi(params.substr(c2 + 1));
		}
	}
	if (kernel_size < 3 || kernel_size > 9 || kernel_size % 2 == 0) kernel_size = 3;
	iteration_num = qBound(1, iteration_num, 10);

	// === 状态灯：膨胀 / 腐蚀 ===
	QHBoxLayout* status_row = new QHBoxLayout();
	QLabel* status_title = new QLabel(QString::fromUtf8("\u64CD\u4F5C\u7C7B\u578B"));
	status_title->setFixedWidth(60);

	QPushButton* status_btn = new QPushButton();
	status_btn->setFixedSize(80, 32);
	status_btn->setCursor(Qt::PointingHandCursor);

	auto update_status_style = [status_btn](bool swell) {
		if (swell) {
			status_btn->setText(QString::fromUtf8("\u81A8\u80C0"));
			status_btn->setStyleSheet(
				"QPushButton { background-color: #4CAF50; color: white; border: none; border-radius: 16px; font-weight: bold; font-size: 13px; }"
				"QPushButton:hover { background-color: #43A047; }");
		} else {
			status_btn->setText(QString::fromUtf8("\u8150\u8680"));
			status_btn->setStyleSheet(
				"QPushButton { background-color: #F44336; color: white; border: none; border-radius: 16px; font-weight: bold; font-size: 13px; }"
				"QPushButton:hover { background-color: #E53935; }");
		}
	};
	update_status_style(is_swell);

	bool* p_swell = new bool(is_swell);
	QObject::connect(status_btn, &QPushButton::clicked, [update_status_style, p_swell]() {
		*p_swell = !(*p_swell);
		update_status_style(*p_swell);
	});

	status_row->addWidget(status_title);
	status_row->addWidget(status_btn);
	status_row->addStretch();
	m_param_layout->addLayout(status_row);

	m_param_layout->addSpacing(12);

	// === 结构元素大小：3 5 7 9（奇数滑块） ===
	QLabel* ks_title = new QLabel(QString::fromUtf8("\u7ED3\u6784\u5143\u7D20\u5927\u5C0F\uFF08\u5947\u6570\uFF09"));
	m_param_layout->addWidget(ks_title);

	QHBoxLayout* mark_row = new QHBoxLayout();
	mark_row->setContentsMargins(0, 0, 0, 0);
	const int marks[] = { 3, 5, 7, 9 };
	for (int m : marks) {
		QLabel* lbl = new QLabel(QString::number(m));
		lbl->setAlignment(Qt::AlignCenter);
		lbl->setStyleSheet("color: #666; font-size: 11px;");
		mark_row->addWidget(lbl);
	}
	m_param_layout->addLayout(mark_row);

	QSlider* ks_slider = new QSlider(Qt::Horizontal);
	ks_slider->setRange(3, 9);
	ks_slider->setValue(kernel_size);
	ks_slider->setSingleStep(2);
	ks_slider->setPageStep(2);
	ks_slider->setTickPosition(QSlider::TicksAbove);
	ks_slider->setTickInterval(2);
	m_param_layout->addWidget(ks_slider);

	QLabel* ks_cur = new QLabel(QString::fromUtf8("\u5F53\u524D\u503C: ") + QString::number(kernel_size));
	ks_cur->setStyleSheet("color: #444;");
	m_param_layout->addWidget(ks_cur);

	m_param_layout->addSpacing(12);

	// === 迭代次数：1–10 ===
	QHBoxLayout* iter_row = new QHBoxLayout();

	QLabel* iter_label = new QLabel(QString::fromUtf8("\u8FED\u4EE3\u6B21\u6570"));
	iter_label->setFixedWidth(60);

	QSlider* iter_slider = new QSlider(Qt::Horizontal);
	iter_slider->setRange(1, 10);
	iter_slider->setValue(iteration_num);

	QLabel* iter_val = new QLabel(QString::number(iteration_num));
	iter_val->setFixedWidth(30);
	iter_val->setAlignment(Qt::AlignRight | Qt::AlignVCenter);

	iter_row->addWidget(iter_label);
	iter_row->addWidget(iter_slider, 1);
	iter_row->addWidget(iter_val);

	m_param_layout->addLayout(iter_row);

	// --- 统一回写 ---
	auto m_update = [n, p_swell, ks_slider, ks_cur, iter_slider, iter_val]() {
		std::string op = *p_swell ? "swell" : "erode";
		int ks = ks_slider->value();
		int it = iter_slider->value();
		ks_cur->setText(QString::fromUtf8("\u5F53\u524D\u503C: ") + QString::number(ks));
		iter_val->setText(QString::number(it));
		n->load_parameter(op + "," + std::to_string(ks) + "," + std::to_string(it));
	};
	QObject::connect(status_btn, &QPushButton::clicked, m_update);
	connect(ks_slider,   &QSlider::valueChanged, m_update);
	connect(iter_slider, &QSlider::valueChanged, m_update);

	m_param_layout->addStretch();
}

void Image_NodeEditor::build_edge_param_ui(node* n) {
	// 解析当前参数: "neighborhood_size:3, threshold_scale:1.500000"
	int neighborhood_size = 3;
	double threshold_scale = 1.5;
	std::string params = n->parameter_return();
	size_t ns_pos = params.find("neighborhood_size");
	if (ns_pos != std::string::npos) {
		size_t colon = params.find(':', ns_pos);
		if (colon != std::string::npos) {
			neighborhood_size = std::stoi(params.substr(colon + 1));
		}
	}
	else {
		size_t pos = params.find(':');
		if (pos != std::string::npos) {
			neighborhood_size = std::stoi(params.substr(pos + 1));
		}
	}
	size_t scale_pos = params.find("threshold_scale");
	if (scale_pos != std::string::npos) {
		size_t colon = params.find(':', scale_pos);
		if (colon != std::string::npos) {
			threshold_scale = std::stod(params.substr(colon + 1));
		}
	}
	neighborhood_size = qBound(3, neighborhood_size, 31);
	if (neighborhood_size % 2 == 0) neighborhood_size++;
	if (neighborhood_size > 31) neighborhood_size = 31;
	threshold_scale = qBound(0.5, threshold_scale, 3.0);

	// 一行: 标签 | 滑块 3–31 奇数邻域 | 数值
	QHBoxLayout* row = new QHBoxLayout();

	QLabel* name_label = new QLabel(QString::fromUtf8("\u90BB\u57DF\u5927\u5C0F"));
	name_label->setFixedWidth(60);

	QSlider* slider = new QSlider(Qt::Horizontal);
	slider->setRange(3, 31);
	slider->setSingleStep(2);
	slider->setPageStep(2);
	slider->setTickPosition(QSlider::TicksAbove);
	slider->setTickInterval(2);
	slider->setValue(neighborhood_size);

	QLabel* val_label = new QLabel(QString::number(neighborhood_size));
	val_label->setFixedWidth(40);
	val_label->setAlignment(Qt::AlignRight | Qt::AlignVCenter);

	row->addWidget(name_label);
	row->addWidget(slider, 1);
	row->addWidget(val_label);

	m_param_layout->addLayout(row);

	QHBoxLayout* scale_row = new QHBoxLayout();

	QLabel* scale_name = new QLabel(QString::fromUtf8("\u9608\u503C\u500D\u7387"));
	scale_name->setFixedWidth(60);

	QSlider* scale_slider = new QSlider(Qt::Horizontal);
	scale_slider->setRange(50, 300);
	scale_slider->setValue(static_cast<int>(threshold_scale * 100));

	QLabel* scale_label = new QLabel(QString::number(threshold_scale, 'f', 2));
	scale_label->setFixedWidth(40);
	scale_label->setAlignment(Qt::AlignRight | Qt::AlignVCenter);

	scale_row->addWidget(scale_name);
	scale_row->addWidget(scale_slider, 1);
	scale_row->addWidget(scale_label);

	m_param_layout->addLayout(scale_row);

	auto update_edge_params = [n, slider, val_label, scale_slider, scale_label]() {
		int val = slider->value();
		if (val % 2 == 0) {
			val += 1;
			if (val > slider->maximum()) val = slider->maximum();
			slider->blockSignals(true);
			slider->setValue(val);
			slider->blockSignals(false);
		}
		double scale = scale_slider->value() / 100.0;
		val_label->setText(QString::number(val));
		scale_label->setText(QString::number(scale, 'f', 2));
		n->load_parameter("neighborhood_size:" + std::to_string(val)
			+ ", threshold_scale:" + std::to_string(scale));
	};
	connect(slider, &QSlider::valueChanged, update_edge_params);
	connect(scale_slider, &QSlider::valueChanged, update_edge_params);

	m_param_layout->addStretch();
}

void Image_NodeEditor::build_imageread_param_ui(node* n) {
	std::string current_path = n->parameter_return();

	// 矩阵框
	QGroupBox* group = new QGroupBox(QString::fromUtf8("\u56FE\u7247\u8DEF\u5F84"));
	QVBoxLayout* box_layout = new QVBoxLayout(group);
	box_layout->setAlignment(Qt::AlignCenter);

	// "+" 按钮
	QPushButton* btn_add = new QPushButton("+");
	btn_add->setFixedSize(60, 60);
	btn_add->setStyleSheet(
		"QPushButton { border: 2px dashed #aaa; border-radius: 8px; font-size: 28px; color: #888; background: transparent; }"
		"QPushButton:hover { border-color: #4CAF50; color: #4CAF50; }");
	btn_add->setCursor(Qt::PointingHandCursor);

	// 文字提示
	QLabel* hint = new QLabel();
	hint->setAlignment(Qt::AlignCenter);
	hint->setWordWrap(true);
	hint->setStyleSheet("color: #888; font-size: 12px;");

	auto update_hint = [hint](const std::string& path) {
		if (path.empty()) {
			hint->setText(QString::fromUtf8("\u70B9\u51FB + \u9009\u62E9\u56FE\u7247\u6587\u4EF6"));
		} else {
			hint->setText(utf8_string_to_qstring(path));
			hint->setStyleSheet("color: #333; font-size: 12px;");
		}
	};
	update_hint(current_path);

	std::string* p_path = new std::string(current_path);
	QObject::connect(btn_add, &QPushButton::clicked, [update_hint, p_path, n]() {
		QString file = QFileDialog::getOpenFileName(nullptr,
			QString::fromUtf8("\u9009\u62E9\u56FE\u7247\u6587\u4EF6"), "",
			"Images (*.png *.jpg *.jpeg *.bmp *.tiff *.tif *.webp)");
		if (!file.isEmpty()) {
			*p_path = qstring_to_utf8_string(file);
			update_hint(*p_path);
			n->load_parameter(*p_path);
		}
	});

	box_layout->addWidget(btn_add);
	box_layout->addSpacing(8);
	box_layout->addWidget(hint);

	m_param_layout->addWidget(group);
	m_param_layout->addStretch();
}

void Image_NodeEditor::build_autosize_param_ui(node* n) {
	std::string current_path = n->parameter_return();

	QGroupBox* group = new QGroupBox(QString::fromUtf8("\u53C2\u8003\u56FE\u7247"));
	QVBoxLayout* box_layout = new QVBoxLayout(group);
	box_layout->setAlignment(Qt::AlignCenter);

	QPushButton* btn_add = new QPushButton("+");
	btn_add->setFixedSize(60, 60);
	btn_add->setStyleSheet(
		"QPushButton { border: 2px dashed #aaa; border-radius: 8px; font-size: 28px; color: #888; background: transparent; }"
		"QPushButton:hover { border-color: #4CAF50; color: #4CAF50; }");
	btn_add->setCursor(Qt::PointingHandCursor);

	QLabel* hint = new QLabel();
	hint->setAlignment(Qt::AlignCenter);
	hint->setWordWrap(true);
	hint->setStyleSheet("color: #888; font-size: 12px;");

	auto update_hint = [hint](const std::string& path) {
		if (path.empty()) {
			hint->setText(QString::fromUtf8("\u70B9\u51FB + \u9009\u62E9\u53C2\u8003\u56FE\u7247"));
		} else {
			hint->setText(utf8_string_to_qstring(path));
			hint->setStyleSheet("color: #333; font-size: 12px;");
		}
	};
	update_hint(current_path);

	std::string* p_path = new std::string(current_path);
	QObject::connect(btn_add, &QPushButton::clicked, [update_hint, p_path, n]() {
		QString file = QFileDialog::getOpenFileName(nullptr,
			QString::fromUtf8("\u9009\u62E9\u53C2\u8003\u5C3A\u5BF8\u56FE\u7247"), "",
			"Images (*.png *.jpg *.jpeg *.bmp *.tiff *.tif *.webp)");
		if (!file.isEmpty()) {
			*p_path = qstring_to_utf8_string(file);
			update_hint(*p_path);
			n->load_parameter(*p_path);
		}
	});

	box_layout->addWidget(btn_add);
	box_layout->addSpacing(8);
	box_layout->addWidget(hint);

	m_param_layout->addWidget(group);
	m_param_layout->addStretch();
}

void Image_NodeEditor::build_imagederive_param_ui(node* n) {
	std::string current_path = n->parameter_return();

	// 矩阵框
	QGroupBox* group = new QGroupBox(QString::fromUtf8("\u5BFC\u51FA\u8DEF\u5F84"));
	QVBoxLayout* box_layout = new QVBoxLayout(group);
	box_layout->setAlignment(Qt::AlignCenter);

	// "+" 按钮
	QPushButton* btn_add = new QPushButton("+");
	btn_add->setFixedSize(60, 60);
	btn_add->setStyleSheet(
		"QPushButton { border: 2px dashed #aaa; border-radius: 8px; font-size: 28px; color: #888; background: transparent; }"
		"QPushButton:hover { border-color: #4CAF50; color: #4CAF50; }");
	btn_add->setCursor(Qt::PointingHandCursor);

	// 文字提示（不同于 imageread）
	QLabel* hint = new QLabel();
	hint->setAlignment(Qt::AlignCenter);
	hint->setWordWrap(true);
	hint->setStyleSheet("color: #888; font-size: 12px;");

	auto update_hint = [hint](const std::string& path) {
		if (path.empty()) {
			hint->setText(QString::fromUtf8("\u70B9\u51FB + \u9009\u62E9\u5BFC\u51FA\u6587\u4EF6\u5939"));
		} else {
			hint->setText(utf8_string_to_qstring(path));
			hint->setStyleSheet("color: #333; font-size: 12px;");
		}
	};
	update_hint(current_path);

	std::string* p_path = new std::string(current_path);
	QObject::connect(btn_add, &QPushButton::clicked, [update_hint, p_path, n]() {
		QString dir = QFileDialog::getExistingDirectory(nullptr,
			QString::fromUtf8("\u9009\u62E9\u5BFC\u51FA\u6587\u4EF6\u5939"), "");
		if (!dir.isEmpty()) {
			*p_path = qstring_to_utf8_string(dir);
			update_hint(*p_path);
			n->load_parameter(*p_path);
		}
	});

	box_layout->addWidget(btn_add);
	box_layout->addSpacing(8);
	box_layout->addWidget(hint);

	m_param_layout->addWidget(group);
	m_param_layout->addStretch();
}

void Image_NodeEditor::build_tailor_param_ui(node* n) {
	// 解析当前参数：多行 "x_left: 0.0\nx_right: 0.0\ny_up: 0.0\ny_down: 0.0\n"
	double x_left = 0.0, x_right = 0.0, y_up = 0.0, y_down = 0.0;
	std::string params = n->parameter_return();

	auto parse_val = [&params](const std::string& key) -> double {
		size_t p = params.find(key + ": ");
		if (p != std::string::npos) {
			size_t end = params.find('\n', p);
			return std::stod(params.substr(p + key.size() + 2, end - p - key.size() - 2));
		}
		return 0.0;
	};
	x_left  = parse_val("x_left");
	x_right = parse_val("x_right");
	y_up    = parse_val("y_up");
	y_down  = parse_val("y_down");

	// 辅助：创建一行 [标签 | 滑块 0–100 | 数值%]
	auto add_edge_row = [this](const QString& label, double ratio,
	                        QSlider*& out_slider, QLabel*& out_label) {
		int pct = static_cast<int>(ratio * 100);
		pct = qBound(0, pct, 100);

		QHBoxLayout* row = new QHBoxLayout();

		QLabel* name_label = new QLabel(label);
		name_label->setFixedWidth(60);

		out_slider = new QSlider(Qt::Horizontal);
		out_slider->setRange(0, 100);
		out_slider->setValue(pct);

		out_label = new QLabel(QString::number(pct) + "%");
		out_label->setFixedWidth(45);
		out_label->setAlignment(Qt::AlignRight | Qt::AlignVCenter);

		row->addWidget(name_label);
		row->addWidget(out_slider, 1);
		row->addWidget(out_label);

		m_param_layout->addLayout(row);
	};

	QSlider *sl, *sr, *su, *sd;
	QLabel  *ll, *lr, *lu, *ld;
	add_edge_row(QString::fromUtf8("\u5DE6\u7F29\u8FDB"), x_left,  sl, ll);
	add_edge_row(QString::fromUtf8("\u53F3\u7F29\u8FDB"), x_right, sr, lr);
	add_edge_row(QString::fromUtf8("\u4E0A\u7F29\u8FDB"), y_up,    su, lu);
	add_edge_row(QString::fromUtf8("\u4E0B\u7F29\u8FDB"), y_down,  sd, ld);

	auto t_update = [n, sl, sr, su, sd, ll, lr, lu, ld]() {
		double xl = sl->value() / 100.0;
		double xr = sr->value() / 100.0;
		double yu = su->value() / 100.0;
		double yd = sd->value() / 100.0;
		ll->setText(QString::number(sl->value()) + "%");
		lr->setText(QString::number(sr->value()) + "%");
		lu->setText(QString::number(su->value()) + "%");
		ld->setText(QString::number(sd->value()) + "%");
		char buf[128];
		snprintf(buf, sizeof(buf),
			"x_left: %.2f\nx_right: %.2f\ny_up: %.2f\ny_down: %.2f\n", xl, xr, yu, yd);
		n->load_parameter(buf);
	};
	connect(sl, &QSlider::valueChanged, t_update);
	connect(sr, &QSlider::valueChanged, t_update);
	connect(su, &QSlider::valueChanged, t_update);
	connect(sd, &QSlider::valueChanged, t_update);

	m_param_layout->addStretch();
}

// =========================== 执行界面 ===========================

void Image_NodeEditor::setup_exec_page() {
	// === 顶部错误栏（固定 60px 高度，可滚动显示多行错误） ===
	m_error_bar = new QTextEdit();
	m_error_bar->setReadOnly(true);
	m_error_bar->setFixedHeight(60);
	m_error_bar->setVerticalScrollBarPolicy(Qt::ScrollBarAsNeeded);
	m_error_bar->setHorizontalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
	m_error_bar->setLineWrapMode(QTextEdit::WidgetWidth);
	m_error_bar->setPlainText(QString::fromUtf8("\u65E0\u9519\u8BEF"));
	m_error_bar->setStyleSheet(
		"QTextEdit { background: #1e1e2a; color: #888; font-size: 13px; "
		"border: none; padding: 4px 8px; }"
	);

	// === 执行画布 ===
	m_exec_canvas = new NodeCanvas();
	m_exec_canvas->set_exec_mode(true);
	m_exec_canvas->setMinimumSize(100, 0);
	// 关键：Ignored 策略让布局完全忽略画布的 sizeHint，避免它贪婪抢占空间
	m_exec_canvas->setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Ignored);
	m_exec_canvas->setViewportUpdateMode(QGraphicsView::FullViewportUpdate);

	// === 右侧按钮栏（120px 固定宽度） ===
	QWidget* btn_panel = new QWidget();
	btn_panel->setFixedWidth(120);
	btn_panel->setStyleSheet("background-color: white;");
	QVBoxLayout* btn_layout = new QVBoxLayout(btn_panel);
	btn_layout->setSpacing(35);
	btn_layout->setContentsMargins(8, 12, 8, 12);

	QPushButton* btn_run_all   = new QPushButton(QString::fromUtf8("\u6267\u884C\u6240\u6709\u5DE5\u4F5C\u6D41"));
	QPushButton* btn_back_edit = new QPushButton(QString::fromUtf8("\u8FD4\u56DE\u7F16\u8F91"));
	QPushButton* btn_reset     = new QPushButton(QString::fromUtf8("\u91CD\u7F6E\u5DE5\u4F5C\u6D41\u72B6\u6001"));

	// 设置按钮样式：深蓝色背景、白色文字、加粗
	QString exec_btn_style = "QPushButton { background-color: #0D47A1; color: white; border: none; border-radius: 4px; font-weight: bold; } "
	                         "QPushButton:hover { background-color: #1565C0; } "
	                         "QPushButton:pressed { background-color: #0A3A7A; }";
	btn_run_all->setStyleSheet(exec_btn_style);
	btn_back_edit->setStyleSheet(exec_btn_style);
	btn_reset->setStyleSheet(exec_btn_style);

	connect(btn_run_all, &QPushButton::clicked, this, [this]() {
		m_mgr->act_all_flow();
		m_exec_canvas->node_scene()->exec_rebuild(m_mgr, m_exec_canvas->width());
		std::string err = m_mgr->get_errors_string();
		if (err.empty()) {
			m_error_bar->setStyleSheet("QTextEdit { background: #1e1e2a; color: #4CAF50; font-size: 13px; border: none; padding: 4px 8px; }");
			m_error_bar->setPlainText(QString::fromUtf8("\u2714 \u65E0\u9519\u8BEF\uFF0C\u6267\u884C\u5B8C\u6210"));
		} else {
			m_error_bar->setStyleSheet("QTextEdit { background: #1e1e2a; color: #DC3232; font-size: 13px; border: none; padding: 4px 8px; }");
			m_error_bar->setPlainText(QString::fromStdString(err));
		}
	});

	// 执行画布节点点击 → 打开详情
	connect(m_exec_canvas->node_scene(), &NodeScene::nodeClicked, this, &Image_NodeEditor::update_detail_panel);

	connect(btn_reset, &QPushButton::clicked, this, [this]() {
		m_mgr->reset_all_states();
		m_exec_canvas->node_scene()->exec_rebuild(m_mgr, m_exec_canvas->width());
		m_error_bar->setStyleSheet("QTextEdit { background: #1e1e2a; color: #888; font-size: 13px; border: none; padding: 4px 8px; }");
		m_error_bar->setPlainText(QString::fromUtf8("\u65E0\u9519\u8BEF"));
	});

	connect(btn_back_edit, &QPushButton::clicked, this, [this]() {
		m_mgr->reset_all_states();
		m_exec_canvas->node_scene()->exec_rebuild(m_mgr, m_exec_canvas->width());
		m_stack->setCurrentIndex(0);
	});

	for (auto* b : { btn_run_all, btn_back_edit, btn_reset }) {
		b->setMinimumHeight(36);
		QFont btn_font = b->font();
		btn_font.setBold(true);
		b->setFont(btn_font);
		btn_layout->addWidget(b);
	}
	btn_layout->addStretch();

	// === 内容区：画布 + 按钮栏（水平布局） ===
	QWidget* content_widget = new QWidget();
	QHBoxLayout* content_layout = new QHBoxLayout(content_widget);
	content_layout->setContentsMargins(0, 0, 0, 0);
	content_layout->setSpacing(0);
	content_layout->addWidget(m_exec_canvas, 1);
	content_layout->addWidget(btn_panel);

	// === 执行页总布局：顶部错误栏(30px) + 内容区(剩余空间) ===
	QWidget* exec_page = new QWidget();
	QVBoxLayout* exec_vbox = new QVBoxLayout(exec_page);
	exec_vbox->setContentsMargins(0, 0, 0, 0);
	exec_vbox->setSpacing(0);
	exec_vbox->addWidget(m_error_bar);         // 固定 30px，不可压缩
	exec_vbox->addWidget(content_widget, 1);   // 剩余空间给内容区

	m_stack->addWidget(exec_page);
}

// =========================== 节点栏点击添加节点 ===========================

void Image_NodeEditor::on_node_list_clicked(QListWidgetItem* item) {
	if (!item || !m_mgr) return;

	std::string type = item->data(Qt::UserRole).toString().toStdString();
	if (type.empty()) return; // 类别标题不可点击
	node* n = node_factory::create_node(type);
	if (!n) return;

	m_mgr->add_node(n);
	m_canvas->node_scene()->rebuild(m_mgr);
}

// =========================== 按钮功能 ===========================

void Image_NodeEditor::on_view_workflows() {
	// 检查主管理器和 JSON 工作流是否都为空
	bool has_main = m_mgr->get_flow_num() > 0;
	flow_manager* json_mgr = m_mgr->get_json_loaded();
	bool has_json = json_mgr && json_mgr->get_flow_num() > 0;
	if (!has_main && !has_json) {
		QMessageBox::information(this,
			QString::fromUtf8("\u63D0\u793A"),
			QString::fromUtf8("\u6682\u65E0\u5DE5\u4F5C\u6D41\uFF0C\u8BF7\u5148\u6DFB\u52A0\u8282\u70B9\u5E76\u8FDE\u7EBF\u3002"));
		return;
	}
	// 用已显示的 stack 宽度减去按钮栏，比 hidden canvas 的 width() 更可靠
	int w = m_stack->width() - 120;
	if (w < 400) w = 800;
	m_exec_canvas->node_scene()->exec_rebuild(m_mgr, w);
	m_error_bar->setStyleSheet("QTextEdit { background: #1e1e2a; color: #888; font-size: 13px; border: none; padding: 4px 8px; }");
	m_error_bar->setPlainText(QString::fromUtf8("\u65E0\u9519\u8BEF"));
	m_stack->setCurrentIndex(1);
}

void Image_NodeEditor::on_save_json() {
	auto reply = QMessageBox::question(this,
		QString::fromUtf8("\u786E\u8BA4"),
		QString::fromUtf8("\u786E\u5B9A\u8981\u5C06\u5F53\u524D\u5DE5\u4F5C\u6D41\u4FDD\u5B58\u4E3AJSON\u6587\u4EF6\u5417\uFF1F"));
	if (reply != QMessageBox::Yes) return;

	QString path = QFileDialog::getSaveFileName(this,
		QString::fromUtf8("\u4FDD\u5B58\u5DE5\u4F5C\u6D41"), "", "JSON Files (*.json)");
	if (path.isEmpty()) return;

	m_mgr->save_workflows_to_json(qstring_to_utf8_string(path));
	QMessageBox::information(this,
		QString::fromUtf8("\u63D0\u793A"),
		QString::fromUtf8("\u4FDD\u5B58\u6210\u529F\uFF01"));
}

void Image_NodeEditor::on_clear_all() {
	auto reply = QMessageBox::question(this,
		QString::fromUtf8("\u786E\u8BA4"),
		QString::fromUtf8("\u786E\u5B9A\u8981\u6E05\u7A7A\u6240\u6709\u5DE5\u4F5C\u6D41\u5417\uFF1F\u6B64\u64CD\u4F5C\u4E0D\u53EF\u64A4\u9500\u3002"));
	if (reply != QMessageBox::Yes) return;

	m_mgr->clear();
	m_canvas->node_scene()->rebuild(m_mgr);
	QMessageBox::information(this,
		QString::fromUtf8("\u63D0\u793A"),
		QString::fromUtf8("\u5DF2\u6E05\u7A7A\u6240\u6709\u5DE5\u4F5C\u6D41\u3002"));
}

void Image_NodeEditor::on_clear_json() {
	auto reply = QMessageBox::question(this,
		QString::fromUtf8("\u786E\u8BA4"),
		QString::fromUtf8("\u786E\u5B9A\u8981\u6E05\u7A7AJSON\u5BFC\u5165\u7684\u5DE5\u4F5C\u6D41\u5417\uFF1F"));
	if (reply != QMessageBox::Yes) return;

	m_mgr->clear_json_loaded();
	QMessageBox::information(this,
		QString::fromUtf8("\u63D0\u793A"),
		QString::fromUtf8("\u5DF2\u6E05\u7A7AJSON\u5BFC\u5165\u7684\u5DE5\u4F5C\u6D41\u3002"));
}

void Image_NodeEditor::on_load_json() {
	auto reply = QMessageBox::question(this,
		QString::fromUtf8("\u786E\u8BA4"),
		QString::fromUtf8("\u786E\u5B9A\u8981\u4ECEJSON\u6587\u4EF6\u52A0\u8F7D\u5DE5\u4F5C\u6D41\u5417\uFF1F\u6B64\u64CD\u4F5C\u4F1A\u6E05\u7A7A\u5F53\u524D\u6240\u6709\u5DE5\u4F5C\u6D41"));
	if (reply != QMessageBox::Yes) return;

	QString path = QFileDialog::getOpenFileName(this,
		QString::fromUtf8("\u52A0\u8F7D\u5DE5\u4F5C\u6D41"), "", "JSON Files (*.json)");
	if (path.isEmpty()) return;

	m_mgr->load_workflows_from_json(qstring_to_utf8_string(path));
	m_canvas->node_scene()->rebuild(m_mgr);
	QMessageBox::information(this,
		QString::fromUtf8("\u63D0\u793A"),
		QString::fromUtf8("\u52A0\u8F7D\u5B8C\u6210\u3002"));
}
