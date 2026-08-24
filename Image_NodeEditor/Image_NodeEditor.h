#pragma once

#include <QtWidgets/QMainWindow>
#include <QListWidget>
#include <QPushButton>
#include <QTextBrowser>
#include <QVBoxLayout>
#include <QStackedWidget>
#include <QLabel>
#include <QTextEdit>
#include "ui_Image_NodeEditor.h"
#include "flow_manager.h"
#include "node_canvas.h"

class Image_NodeEditor : public QMainWindow
{
    Q_OBJECT

public:
    Image_NodeEditor(QWidget *parent = nullptr);
    ~Image_NodeEditor();

private:
    void setup_ui();
    void setup_exec_page();

    Ui::Image_NodeEditorClass ui;
    flow_manager* m_mgr;
    NodeCanvas* m_canvas;
    QListWidget* m_node_list;

    // 节点详情独立窗口
    QWidget* m_detail_win;
    QTextBrowser* m_desc_browser;
    QVBoxLayout* m_param_layout;
    QPushButton* m_btn_preview;
    QPushButton* m_btn_delete;
    node* m_current_node = nullptr;

    void clear_param_area();
    void update_detail_panel(node* n);
    void on_node_list_clicked(QListWidgetItem* item);
    
    // 按钮功能
    void on_view_workflows();
    void on_save_json();
    void on_clear_all();
    void on_clear_json();
    void on_load_json();
    void build_zoom_param_ui(node* n);
    void build_spin_param_ui(node* n);
    void build_slur_param_ui(node* n);
    void build_sharpen_param_ui(node* n);
    void build_bright_param_ui(node* n);
    void build_hue_param_ui(node* n);
    void build_morphology_param_ui(node* n);
    void build_edge_param_ui(node* n);
    void build_imageread_param_ui(node* n);
    void build_imagederive_param_ui(node* n);
    void build_tailor_param_ui(node* n);
    void build_autosize_param_ui(node* n);

    // 执行界面
    QStackedWidget* m_stack;
    NodeCanvas* m_exec_canvas = nullptr;
    QTextEdit* m_error_bar = nullptr;
};
