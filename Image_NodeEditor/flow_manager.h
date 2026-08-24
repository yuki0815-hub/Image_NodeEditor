#pragma once
#include"workflow.h"

// 工作流管理器 —— 管理所有节点和工作流的增删改查、执行、JSON序列化
class flow_manager {
private:
	workflow* all_flow[100] = { NULL };
	int flow_num = 0;
	node* all_node[200] = { NULL };
	int node_num = 0;
	std::string json_load_error;
	flow_manager* json_loaded = nullptr;
	flow_manager* preview = nullptr;
public:
	~flow_manager();
	void add_node(node* node);
	void add_node_only(node* node);
	void add_flow(workflow* wf);
	node* find_node_by_id(const std::string& id);
	void connect_node_branch(node* node1, node* node2);
	void connect_node_lengthen(node* node1, node* node2);
	void delete_node(node* node);
	void disconnect_node(node* node1, node* node2);
	bool is_flow_noneed(workflow* flow);
	void act_all_flow();
	void check_no_empty();
	void delete_flow(workflow* flow);
	workflow* find_flow(node* node);
	workflow* find_head_flow(node* node);
	void save_workflows_to_json(const std::string& filepath);
	void load_workflows_from_json(const std::string& filepath,
		const std::string& input_override = "",
		const std::string& output_override = "");
	void act_workflows_from_json(const std::string& filepath,
		const std::string& input_override = "",
		const std::string& output_override = "");
	void report_errors();
	std::string get_errors_string();
	void clear();
	void clear_json_loaded();
	void reset_all_states();
	void preview_node(node* node);
	bool is_tail_node(node* node);

	// 画布只读接口
	int get_flow_num() const { return flow_num; }
	int get_node_num() const { return node_num; }
	workflow* get_flow(int i) const { return (i >= 0 && i < flow_num) ? all_flow[i] : nullptr; }
	node* get_node(int i) const { return (i >= 0 && i < node_num) ? all_node[i] : nullptr; }
	flow_manager* get_json_loaded() const { return json_loaded; }
};