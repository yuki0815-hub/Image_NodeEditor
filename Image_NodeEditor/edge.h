#pragma once
#include"flow_manager.h"

// 边缘加强节点 —— 检测图像边缘轮廓
class edge :public node {
private:
	int neighborhood_size;
	double threshold_scale;
public:
	edge();
	edge(std::string id);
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
