#pragma once
#include"flow_manager.h"

// 读图节点 —— 从磁盘加载图片作为工作流输入
class imageread :public node {
private:
	std::string image_path;
public:
	imageread();
	imageread(std::string id);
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
