#include"flow_manager.h"

workflow::workflow() {
	len_flow = 0;
	is_wrong = false;
	error_message = "工作流正常";
}
workflow::workflow(node* node) {
	len_flow = 0;
	is_wrong = false;
	error_message = "工作流正常";
	add_node(node);
}
bool workflow::is_node_in(node* node) {
	for (int i = 0; i < len_flow; i++) {
		if (node->is_same_node(flow[i])) return true;
	}
	return false;
}
void workflow::merge_flow(workflow* other) {
	for (int i = 0; i < other->len_flow; i++) {
		add_node(other->flow[i]);
	}
}
bool workflow::is_same_flow(workflow* other) {
	if (len_flow != other->len_flow) return false;
	int len = len_flow;
	for (int i = 0; i < len; i++) {
		if (!(flow[i]->is_same_node(other->flow[i])))return false;
	}
	return true;
}
void workflow::add_node(node* node) {
	flow[len_flow] = node;
	len_flow++;
}
node* workflow::get_flow_head() {
	if(flow[0]) return flow[0];
	return nullptr;
}
// 按顺序执行工作流中所有节点的图像处理
void workflow::act_flow() {
	for (int i = 0; i < len_flow-1; i++) {
		if (is_wrong==false) {
			flow[i]->process_image();
			flow[i + 1]->get_input_image(flow[i]->get_output_image());
			find_error();
		}
		else {
			return;
		}
	}
	if (!is_wrong) {
		flow[len_flow - 1]->process_image();
		find_error();
	}
}
// 从指定节点处拆分工作流，返回后半部分
workflow* workflow::split_flow(node* node) {
	if (!(is_node_in(node))) return nullptr;
	int new_len = 0;
	for (int i = 0; i < len_flow; i++) {
		if (flow[i]->is_same_node(node)) {
			new_len = i + 1;
			break;
		}
	}
	workflow* last_flow = new workflow;
	for (int i = new_len; i < len_flow; i++) {
		last_flow->add_node(flow[i]);
		flow[i] = nullptr;
	}
	len_flow = new_len;
	return last_flow;
}
void workflow::delete_last_node() {
	if (len_flow > 0) {
		flow[len_flow - 1] = nullptr;
		len_flow--;
	}
}
int workflow::get_len_flow() {
	return len_flow;
}
int workflow::where_node_in(node* node) {
	for (int i = 0; i < len_flow; i++) {
		if (flow[i]->is_same_node(node)) return i;
	}
	return -1;
}
node* workflow::return_flow_node(int i) {
	if (i >= 0 && i < len_flow) return flow[i];
	return nullptr;
}
bool workflow::is_flow_include(workflow* other) {
	if (!other) return false;
	if (len_flow <= other->len_flow) return false;
	for (int i = 0; i < other->len_flow; i++) {
		if (!flow[i] || !other->flow[i]) return false;
		if (flow[i]->is_same_node(other->flow[i]) == false) return false;
	}
	return true;
}
void workflow::find_error() {
	is_wrong = false;
	error_message = "工作流正常";
	for (int i = 0; i < len_flow; i++) {
		if (flow[i] && flow[i]->get_is_wrong() == true) {
			is_wrong = true;
			error_message = flow[i]->error_return();
			break;
		}
	}
}
bool workflow::get_is_wrong() {
	return is_wrong;
}
std::string workflow::error_return() {
	return error_message;
}

// 重置工作流内所有节点状态
void workflow::reset_state() {
	for (int i = 0; i < len_flow; i++) {
		if (flow[i])
			flow[i]->reset_state();
	}
	is_wrong = false;
	error_message = "工作流正常";
}