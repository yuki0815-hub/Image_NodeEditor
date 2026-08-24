#pragma once
#include"flow_manager.h"

// 裁剪节点 —— 按比例裁剪图像区域
class tailor :public node {
private:
	double x_left;
	double x_right;
	double y_up;
	double y_down;
public:
	tailor();
	tailor(std::string id);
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