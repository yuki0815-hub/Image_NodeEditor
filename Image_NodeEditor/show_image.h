#pragma once
#include"flow_manager.h"

// 显示节点 —— 在OpenCV窗口中实时显示图像
class show_image :public node {

public:
	show_image();
	show_image(std::string id);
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