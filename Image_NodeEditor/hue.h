#pragma once
#include"flow_manager.h"

// 色相调整节点 —— 旋转图像色相角
class hue :public node {
private:
	double hue_angle;
public:
	hue();
	hue(std::string id);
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