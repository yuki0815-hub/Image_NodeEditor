#pragma once
#include"flow_manager.h"

// 尺寸调整节点 —— 将输入图像缩放至与参考图片相同尺寸
class autosize :public node {
private:
	std::string ref_image_path;
	cv::Mat ref_image;
public:
	autosize();
	autosize(std::string id);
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
