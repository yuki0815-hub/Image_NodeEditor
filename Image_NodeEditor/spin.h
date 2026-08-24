#pragma once
#include"flow_manager.h"

// 旋转节点 —— 按角度旋转图像
class spin :public node {
private:
	double angle;
	cv::Scalar fill_color;
public:
	spin();
	spin(std::string id);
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