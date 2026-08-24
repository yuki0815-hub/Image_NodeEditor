#pragma once
#include"flow_manager.h"

// 反相节点 —— 对图像进行颜色反色处理
class opposition :public node {
public:
	opposition();
	opposition(std::string id);
	void set_parameter();
	void draw_node();
	std::string get_description();
	void process_image();
	bool is_muiti_input();
	void get_input_image(cv::Mat image);
	cv::Mat get_output_image();
	std::string parameter_return();
	bool legal_check();
};