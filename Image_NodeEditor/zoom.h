#pragma once
#include"flow_manager.h"

// 缩放节点 —— 按比例放大或缩小图像
class zoom :public node {
private:
	double x_scale;
	double y_scale;
public:
	zoom();
	zoom(std::string id);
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