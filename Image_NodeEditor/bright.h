#pragma once
#include"flow_manager.h"

// 亮度调整节点 —— 调整图像整体亮度
class bright :public node {
private:
	double bright_change;
public:
	bright();
	bright(std::string id);
	void set_parameter();
	void draw_node();
	std::string get_description();
	void process_image();
	bool is_muiti_input();
	void get_input_image(cv::Mat image);
	cv::Mat get_output_image();
	std::string parameter_return();
	bool legal_check();
	void load_parameter(const std::string& params) override;
};