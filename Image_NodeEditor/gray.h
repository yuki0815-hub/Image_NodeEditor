#pragma once
#include"flow_manager.h"

// 灰度化节点 —— 将彩色图像转为灰度图
class gray :public node {
public:
	gray();
	gray(std::string id);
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