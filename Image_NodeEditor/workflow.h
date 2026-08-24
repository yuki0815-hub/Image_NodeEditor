#pragma once
#include"node.h"

// 工作流类 —— 有序的节点链，按顺序传递图像并执行
class workflow {
private:
	node* flow[100] = {NULL};
	int len_flow;
	bool is_wrong;
	std::string error_message;
public:
	workflow();
	workflow(node* node);
	bool is_node_in(node* node);
	int where_node_in(node* node);
	node* return_flow_node(int i);
	void merge_flow(workflow* other);
	workflow* split_flow(node* node);
	bool is_same_flow(workflow* other);
	void add_node(node* node);
	void delete_last_node();
	int get_len_flow();
	bool is_flow_include(workflow* other);
	node* get_flow_head();
	void act_flow();
	void find_error();
	bool get_is_wrong();
	std::string error_return();
	void reset_state();
};