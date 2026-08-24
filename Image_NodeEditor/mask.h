#pragma once
#include"flow_manager.h"

// 蒙版混合节点 —— 根据蒙版图混合两张输入图像（多输入）
class mask :public node {
private:
	cv::Mat mask_image[3];
	cv::Mat image1;
	cv::Mat iamge2;
	cv::Mat image_mask;
	int input_num;
public:
	mask();
	mask(std::string id);
	void set_parameter();
	void draw_node();
	std::string get_description();
	void process_image();
	bool is_muiti_input();
	void get_input_image(cv::Mat image);
	cv::Mat get_output_image();
	std::string parameter_return();
	bool legal_check();
	void input_check();
	void reset_state();
};