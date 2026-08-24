#pragma once
#include "node.h"

// 节点工厂 —— 根据类型字符串创建对应的节点实例
class node_factory {
public:
	// 创建空白节点
	static node* create_node(std::string node_type);
	// 创建带ID和参数的节点（用于JSON加载）
	static node* create_node(std::string node_type, std::string node_id, std::string params);
};
