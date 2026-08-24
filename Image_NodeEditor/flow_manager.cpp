#include"flow_manager.h"
#include"nodefactory.h"
#include"image_io_utils.h"
#include <iostream>
#include <QJsonDocument>
#include <QJsonObject>
#include <QJsonArray>
#include <QFile>
#include <set>

flow_manager::~flow_manager() {
	for (int i = 0; i < 100; i++) {
		if (all_flow[i]) {
			delete all_flow[i];
			all_flow[i] = nullptr;
		}
	}
	for (int i = 0; i < 200; i++) {
		if (all_node[i]) {
			delete all_node[i];
			all_node[i] = nullptr;
		}
	}
	if (json_loaded) delete json_loaded;
	if (preview) delete preview;
}
// =========================== 节点与工作流管理 ===========================
void flow_manager::add_node(node* node) {
	all_flow[flow_num] = new workflow(node);
	flow_num++;
	all_node[node_num] = node;
	node_num++;
	node->set_has_workflow(true);
}//将节点新建为一个工作流，加入管理器中
void flow_manager::add_node_only(node* node) {
	all_node[node_num] = node;
	node_num++;
}//仅将节点加入节点数组，不创建工作流
void flow_manager::add_flow(workflow* wf) {
	all_flow[flow_num] = wf;
	flow_num++;
}//将已构造好的工作流加入管理器
// =========================== 连接操作 ===========================
void flow_manager::connect_node_branch(node* node1, node* node2) {
	//node1不是尾节点时的处理，进行合并，产生一条新的工作流，删除后工作流
	workflow* front_flow;
	if (node1->is_muiti_input()) {
		front_flow = find_head_flow(node1);
	}
	//若头节点为多输入节点，则找到以该节点为头的工作流
	else {
		front_flow = find_flow(node1);
	}
	//否则找到任意包含该节点的工作流即可
	if (!front_flow) return;

	// 多输入节点特殊处理：不遍历后工作流，直接加入
	if (node2->is_muiti_input()) {
		workflow* sum_flow = new workflow();
		for (int i = 0; i <= front_flow->where_node_in(node1); i++) {
			sum_flow->add_node(front_flow->return_flow_node(i));
		}
		sum_flow->add_node(node2);
		all_flow[flow_num] = sum_flow;
		flow_num++;
		return;
	}

	// 找到所有以node2为头的工作流
	workflow* last_flows[20] = { nullptr };
	int last_num = 0;
	for (int i = 0; i < flow_num; i++) {
		if (node2->is_same_node(all_flow[i]->get_flow_head())) {
			last_flows[last_num] = all_flow[i];
			last_num++;
		}
	}
	if (last_num == 0) return;

	// 逐条进行分支操作
	for (int k = 0; k < last_num; k++) {
		if (front_flow->get_flow_head()->is_same_node(last_flows[k]->get_flow_head())) continue;
		workflow* sum_flow = new workflow();
		for (int i = 0; i <= front_flow->where_node_in(node1); i++) {
			sum_flow->add_node(front_flow->return_flow_node(i));
		}
		sum_flow->merge_flow(last_flows[k]);
		all_flow[flow_num] = sum_flow;
		flow_num++;
		delete_flow(last_flows[k]);
	}
}
void flow_manager::connect_node_lengthen(node* node1, node* node2) {
	//node1为尾节点时的处理，直接修改前工作流，不加入新工作流
	workflow* front_flow;
	if (node1->is_muiti_input()) {
		front_flow = find_head_flow(node1);
	}
	//若头节点为多输入节点，则找到以该节点为头的工作流
	else {
		front_flow = find_flow(node1);
	}
	//否则找到任意包含该节点的工作流即可
	if (!front_flow) return;

	// 多输入节点特殊处理：不遍历后工作流，直接追加
	if (node2->is_muiti_input()) {
		front_flow->add_node(node2);
		return;
	}

	// 找到所有以node2为头的工作流
	workflow* last_flows[20] = { nullptr };
	int last_num = 0;
	for (int i = 0; i < flow_num; i++) {
		if (node2->is_same_node(all_flow[i]->get_flow_head())) {
			last_flows[last_num] = all_flow[i];
			last_num++;
		}
	}
	if (last_num == 0) return;
	if (front_flow->get_flow_head()->is_same_node(last_flows[0]->get_flow_head())) return;

	// 第一条执行延长操作
	front_flow->merge_flow(last_flows[0]);
	delete_flow(last_flows[0]);

	// 剩余的逐条执行分支操作
	for (int k = 1; k < last_num; k++) {
		if (front_flow->get_flow_head()->is_same_node(last_flows[k]->get_flow_head())) continue;
		workflow* sum_flow = new workflow();
		for (int i = 0; i <= front_flow->where_node_in(node1); i++) {
			sum_flow->add_node(front_flow->return_flow_node(i));
		}
		sum_flow->merge_flow(last_flows[k]);
		all_flow[flow_num] = sum_flow;
		flow_num++;
		delete_flow(last_flows[k]);
	}
}
// =========================== 删除操作 ===========================
void flow_manager::delete_node(node* node) {
	workflow* tempflow[20] = { NULL };
	int temp_num = 0;
	for (int i = 0; i < flow_num; i++) {
		if (all_flow[i]->is_node_in(node)) {
			tempflow[temp_num] = all_flow[i];
			temp_num++;
		}
	}//找到全部包含该节点的工作流，储存在临时数组中
	for (int i = 0; i < temp_num; i++) {
		workflow* p = tempflow[i]->split_flow(node);
		if (p->get_len_flow() == 1 && (p->get_flow_head())->is_muiti_input()) {
			continue;
		}//如果后工作流是一个单独的多输入节点，则不加入管理器
		all_flow[flow_num] = p;
		flow_num++;
	}//将分割出的后工作流加入管理器中
	for (int i = 0; i < temp_num; i++) {
		tempflow[i]->delete_last_node();
	}
	//将前工作流的尾节点删除
	//节点内存的释放统一在管理器的析构中进行
	check_no_empty();
	//检查并去除空工作流
	for (int i = 0; i < temp_num; i++) {
		for (int j = i + 1; j < temp_num; j++) {
			if (tempflow[i] && tempflow[j] && tempflow[i]->is_same_flow(tempflow[j])) {
				delete_flow(tempflow[j]);
				tempflow[j] = nullptr;
			}
		}
	}//对前工作流去重
	for (int i = 0; i < temp_num; i++) {
		if (tempflow[i] && is_flow_noneed(tempflow[i])) {
			delete_flow(tempflow[i]);
			tempflow[i] = nullptr;
		}
	}//去除多余的前工作流
}
void flow_manager::disconnect_node(node* node1, node* node2) {
	workflow* tempflow[20] = { NULL };
	int temp_num = 0;
	for (int i = 0; i < flow_num; i++) {
		if (all_flow[i]->is_node_in(node1)&& all_flow[i]->is_node_in(node2)) {
			tempflow[temp_num] = all_flow[i];
			temp_num++;
		}
	}//找到全部包含该连线的工作流，储存在临时数组中
	for (int i = 0; i < temp_num; i++) {
		workflow* p = tempflow[i]->split_flow(node1);
		if (p->get_len_flow() == 1 && (p->get_flow_head())->is_muiti_input()) {
			continue;
		}//如果后工作流是一个单独的多输入节点，则不加入管理器
		all_flow[flow_num] = p;
		flow_num++;
	}//将分割出的后工作流加入管理器中
	for (int i = 0; i < temp_num; i++) {
		for (int j = i + 1; j < temp_num; j++) {
			if(tempflow[i] && tempflow[j] && tempflow[i]->is_same_flow(tempflow[j])) {
				delete_flow(tempflow[j]);
				tempflow[j] = nullptr;
			}
		}
	}//对前工作流去重
	for (int i = 0; i < temp_num; i++) {
		if (tempflow[i] && is_flow_noneed(tempflow[i])) {
			delete_flow(tempflow[i]);
			tempflow[i] = nullptr;
		}
	}//去除多余的前工作流
}
// =========================== 清理与查找 ===========================
void flow_manager::check_no_empty() {
	for (int i = 0; i < flow_num; i++) {
		if(!all_flow[i]->get_flow_head()) {
			delete_flow(all_flow[i]);
			i--;
		}
	}
}
void flow_manager::delete_flow(workflow* flow) {
	for(int i=0; i < flow_num; i++) {
		if(all_flow[i] == flow) {
			for (int j = i; j < flow_num - 1; j++) {
				all_flow[j] = all_flow[j + 1];
			}
			all_flow[flow_num - 1] = nullptr;
			flow_num--;
			delete flow;
			return;
		}
	}
}
workflow* flow_manager::find_flow(node* node) {
	for (int i = 0; i < flow_num; i++) {
		if (all_flow[i]->is_node_in(node)) {
			return all_flow[i];
		}
	}
	return nullptr;
}
workflow* flow_manager::find_head_flow(node* node) {
	for (int i = 0; i < flow_num; i++) {
		if (all_flow[i]->is_node_in(node)) {
			if (node->is_same_node(all_flow[i]->get_flow_head())) {
				return all_flow[i];
			}
		}
	}
	return nullptr;
}
node* flow_manager::find_node_by_id(const std::string& id) {
	for (int i = 0; i < node_num; i++) {
		if (all_node[i] && all_node[i]->get_node_id() == id) {
			return all_node[i];
		}
	}
	return nullptr;
}
bool flow_manager::is_flow_noneed(workflow* flow) {
	for (int i = 0; i < flow_num; i++) {
		if (all_flow[i]->is_flow_include(flow)) {
			return true;
		}
	}
	return false;
}
// =========================== 执行与预览 ===========================
void flow_manager::act_all_flow() {
	workflow* tempflow[20] = { NULL };
	int temp_num = 0;
	for (int i = 0; i < flow_num; i++) {
		if (all_flow[i]->get_flow_head()->is_muiti_input()) {
			if (!all_flow[i]->get_flow_head()->get_is_inputed()) {
				tempflow[temp_num] = all_flow[i];
				temp_num++;
				continue;
			}
		}
		all_flow[i]->act_flow();
		for (int k = 0; k < temp_num; k++) {
			if (tempflow[k]->get_flow_head()->get_is_inputed()) {
				tempflow[k]->act_flow();
				for(int j = k; j < temp_num-1; j++) {
					tempflow[j] = tempflow[j + 1];
				}
				tempflow[temp_num - 1] = nullptr;
				temp_num--;
			}
		}
	}
	if (json_loaded) {
		json_loaded->act_all_flow();
	}
}

// =========================== JSON序列化 ===========================
void flow_manager::save_workflows_to_json(const std::string& filepath) {
	QJsonArray nodes_json;
	QJsonArray workflows_json;
	std::set<std::string> seen_ids;

	for (int i = 0; i < flow_num; i++) {
		QJsonArray flow_ids;
		int len = all_flow[i]->get_len_flow();
		for (int j = 0; j < len; j++) {
			node* n = all_flow[i]->return_flow_node(j);
			if (!n) continue;
			std::string id = n->get_node_id();
			flow_ids.append(utf8_string_to_qstring(id));

			if (seen_ids.find(id) == seen_ids.end()) {
				seen_ids.insert(id);
				std::string type = id;
				while (!type.empty() && std::isdigit(type.back())) {
					type.pop_back();
				}
				QJsonObject node_obj;
				node_obj["id"] = utf8_string_to_qstring(id);
				node_obj["type"] = utf8_string_to_qstring(type);
				node_obj["params"] = utf8_string_to_qstring(n->parameter_return());
				nodes_json.append(node_obj);
			}
		}
		workflows_json.append(flow_ids);
	}

	QJsonObject root;
	root["nodes"] = nodes_json;
	root["workflows"] = workflows_json;

	QJsonDocument doc(root);
	QFile file(QString::fromUtf8(filepath.c_str()));
	if (file.open(QIODevice::WriteOnly)) {
		file.write(doc.toJson(QJsonDocument::Indented));
		file.close();
	}
}
void flow_manager::clear() {
	for (int i = 0; i < flow_num; i++) {
		delete all_flow[i];
		all_flow[i] = nullptr;
	}
	flow_num = 0;
	for (int i = 0; i < node_num; i++) {
		delete all_node[i];
		all_node[i] = nullptr;
	}
	node_num = 0;
	json_load_error = "";
	if (json_loaded) {
		delete json_loaded;
		json_loaded = nullptr;
	}
	if (preview) {
		delete preview;
		preview = nullptr;
	}
}
void flow_manager::clear_json_loaded() {
	if (json_loaded) {
		delete json_loaded;
		json_loaded = nullptr;
	}
	json_load_error = "";
}

void flow_manager::reset_all_states() {
	for (int i = 0; i < flow_num; i++) {
		if (all_flow[i])
			all_flow[i]->reset_state();
	}
	if (json_loaded)
		json_loaded->reset_all_states();
}

void flow_manager::load_workflows_from_json(const std::string& filepath,
	const std::string& input_override,
	const std::string& output_override) {
	QFile file(QString::fromUtf8(filepath.c_str()));
	if (!file.open(QIODevice::ReadOnly)) {
		json_load_error = "无法打开JSON文件: " + filepath;
		return;
	}
	QByteArray data = file.readAll();
	file.close();

	QJsonDocument doc = QJsonDocument::fromJson(data);
	if (!doc.isObject()) {
		json_load_error = "JSON格式无效: " + filepath;
		return;
	}
	QJsonObject root = doc.object();

	// 校验关键字段
	if (!root.contains("nodes") || !root["nodes"].isArray()) {
		json_load_error = "JSON缺少nodes字段或格式错误";
		return;
	}
	if (!root.contains("workflows") || !root["workflows"].isArray()) {
		json_load_error = "JSON缺少workflows字段或格式错误";
		return;
	}

	// 校验通过，清空主管理器的工作流和节点（不含 json_loaded，下方会单独处理）
	for (int i = 0; i < flow_num; i++) {
		delete all_flow[i];
		all_flow[i] = nullptr;
	}
	flow_num = 0;
	for (int i = 0; i < node_num; i++) {
		delete all_node[i];
		all_node[i] = nullptr;
	}
	node_num = 0;
	if (preview) { delete preview; preview = nullptr; }

	// 初始化 json_loaded（清空旧的 JSON 数据）
	if (json_loaded) { delete json_loaded; json_loaded = nullptr; }
	json_loaded = new flow_manager();

	// 阶段一：创建所有节点，加入all_node
	QJsonArray nodes_array = root["nodes"].toArray();
	for (int i = 0; i < nodes_array.size(); i++) {
		QJsonObject obj = nodes_array[i].toObject();
		std::string type = qstring_to_utf8_string(obj["type"].toString());
		std::string id = qstring_to_utf8_string(obj["id"].toString());
		std::string params = qstring_to_utf8_string(obj["params"].toString());

		// 命令行覆盖：--input 覆盖所有 imageread，--output 覆盖所有 imagederive
		if (type == "imageread" && !input_override.empty())
			params = input_override;
		else if (type == "imagederive" && !output_override.empty())
			params = output_override;

		node* n = node_factory::create_node(type, id, params);
		if (n) json_loaded->add_node_only(n);
	}

	// 阶段二：逐条创建工作流，按id查找节点并加入
	QJsonArray workflows_array = root["workflows"].toArray();
	for (int i = 0; i < workflows_array.size(); i++) {
		QJsonArray flow_ids = workflows_array[i].toArray();
		if (flow_ids.size() == 0) continue;
		workflow* wf = new workflow();
		for (int j = 0; j < flow_ids.size(); j++) {
			std::string id = qstring_to_utf8_string(flow_ids[j].toString());
			node* n = json_loaded->find_node_by_id(id);
			if (n) wf->add_node(n);
		}
		if (wf->get_len_flow() > 0) {
			json_loaded->add_flow(wf);
		}
		else {
			delete wf;
		}
	}
}
void flow_manager::act_workflows_from_json(const std::string& filepath,
	const std::string& input_override,
	const std::string& output_override) {
	if (json_loaded) { delete json_loaded; json_loaded = nullptr; }
	json_loaded = new flow_manager();
	load_workflows_from_json(filepath, input_override, output_override);

	if (!json_load_error.empty()) {
		std::cout << "=== 工作流执行报告 ===" << std::endl;
		std::cout << "[JSON加载错误] " << json_load_error << std::endl;
		return;
	}

	json_loaded->act_all_flow();
	json_loaded->report_errors();
}

void flow_manager::report_errors() {
	std::cout << "=== 工作流执行报告 ===" << std::endl;

	if (!json_load_error.empty()) {
		std::cout << "[JSON加载错误] " << json_load_error << std::endl;
		return;
	}

	bool has_error = false;
	for (int i = 0; i < flow_num; i++) {
		int len = all_flow[i]->get_len_flow();
		for (int j = 0; j < len; j++) {
			node* n = all_flow[i]->return_flow_node(j);
			if (n && n->get_is_wrong()) {
				has_error = true;
				std::cout << "[工作流" << i << " 节点 " << n->get_node_id()
					<< "] " << n->error_return() << std::endl;
			}
		}
	}
	if (!has_error) {
		std::cout << "流程正常，执行完成" << std::endl;
	}
}

std::string flow_manager::get_errors_string() {
	if (!json_load_error.empty())
		return "JSON加载错误: " + json_load_error;

	std::string result;
	bool has_error = false;
	for (int i = 0; i < flow_num; i++) {
		int len = all_flow[i]->get_len_flow();
		for (int j = 0; j < len; j++) {
			node* n = all_flow[i]->return_flow_node(j);
			if (n && n->get_is_wrong()) {
				has_error = true;
				if (!result.empty()) result += "\n";
				result += "[工作流" + std::to_string(i) + " 节点 " + n->get_node_id() + "] " + n->error_return();
			}
		}
	}
	if (json_loaded) {
		std::string json_err = json_loaded->get_errors_string();
		if (!json_err.empty()) {
			if (!result.empty()) result += "\n";
			result += json_err;
			has_error = true;
		}
	}
	if (!has_error)
		return "";
	return result;
}

void flow_manager::preview_node(node* node1) {
	preview = new flow_manager();
	int muiti_num = 0;
	for (int i = 0; i < flow_num; i++) {
		if (all_flow[i]->is_node_in(node1)) {
			preview->add_flow(all_flow[i]);
			if(all_flow[i]->get_flow_head()->is_muiti_input()) {
				muiti_num++;
			}
		}
	}//所有直接与node1有关的工作流
	if (node1->is_muiti_input()) {
		muiti_num--;
	}
	while (muiti_num > 0) {
		for (int i = 0; i < preview->flow_num; i++) {
			if (preview->all_flow[i]->get_flow_head()->is_muiti_input()) {
				if (preview->all_flow[i]->get_flow_head()->is_same_node(node1)) {
					continue;
				}
				for (int j = 0; j < flow_num; j++) {
					if(all_flow[j]->is_node_in(preview->all_flow[i]->get_flow_head())) {
						if (all_flow[j]->is_same_flow(preview->all_flow[i])) {
							continue;
						}
						preview->add_flow(all_flow[j]);
						if (all_flow[j]->get_flow_head()->is_muiti_input()) {
							muiti_num++;
						}
					}
				}
				muiti_num--;
			}
		}
	}//搜集所有多输入节点需要的工作流
	workflow* p;
	if (node1->is_muiti_input()) {
		p = preview->find_head_flow(node1);
	}
	else {
		p = preview->find_flow(node1);
	}
	node* pre_node = node_factory::create_node("show_image");
	workflow* new_flow = new workflow;
	for (int i = 0; i <= p->where_node_in(node1); i++) {
		new_flow->add_node(p->return_flow_node(i));
	}
	new_flow->add_node(pre_node);
	for (int i = 0; i < preview->flow_num; i++) {
		if(preview->all_flow[i]->is_same_flow(p)) {
			preview->all_flow[i] = new_flow;
		}
	}
	preview->act_all_flow();
	// 预览执行后重置所有工作流和节点的状态（is_inputed、is_wrong、error_message、image等）
	reset_all_states();
	delete pre_node;
	delete new_flow;
	for (int i = 0; i < 100; i++) {
		if(preview->all_flow[i]) {
			preview->all_flow[i] = nullptr;
		}
	}
	delete preview;
	preview = nullptr;
}
bool flow_manager::is_tail_node(node* node) {
	bool in_any = false;
	for (int i = 0; i < flow_num; i++) {
		if (all_flow[i]->is_node_in(node)) {
			in_any = true;
			if (all_flow[i]->where_node_in(node) != all_flow[i]->get_len_flow() - 1) {
				return false;
			}
		}
	}
	return in_any;
}
