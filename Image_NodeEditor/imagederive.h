#pragma once
#include"flow_manager.h"

// 导出节点 —— 将图像保存到磁盘
class imagederive :public node {
private:
	std::string export_path;
public:
	imagederive();
	imagederive(std::string id);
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