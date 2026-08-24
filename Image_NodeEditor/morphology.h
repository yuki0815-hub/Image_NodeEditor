#pragma once
#include"flow_manager.h"

// 形态学操作节点 —— 支持膨胀与腐蚀
class morphology :public node {
private:
	bool is_swell;
	int kernel_size;
	int iteration_num;
public:
	morphology();
	morphology(std::string id);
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