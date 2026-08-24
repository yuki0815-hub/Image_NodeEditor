#pragma once
#include"flow_manager.h"

// 模糊节点 —— 对图像进行高斯模糊
class slur :public node {
private:
	int kernel_size;
public:
	slur();
	slur(std::string id);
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