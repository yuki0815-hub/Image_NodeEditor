#pragma once
#include"flow_manager.h"

// 锐化节点 —— 增强图像边缘细节
class sharpen :public node {
private:
	double alpha;
public:
	sharpen();
	sharpen(std::string id);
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