#include"sharpen.h"

sharpen::sharpen() :node("sharpen"+std::to_string(get_random()))
{
	alpha = 0;
}
sharpen::sharpen(std::string id) :node(id)
{
	alpha = 0;
}
void sharpen::draw_node() {}

std::string sharpen::get_description() { return "\u5BF9\u56FE\u50CF\u8FDB\u884C\u9510\u5316\u5904\u7406\uFF0C\u589E\u5F3A\u8FB9\u7F18\u548C\u7EC6\u8282"; }

void sharpen::set_parameter()
{
	//参数设置界面，设置锐化强度系数alpha
}
void sharpen::process_image()
{
	if (!is_inputed) {
		is_wrong = true;
		error_message = "节点未输入";
		return;
	}
	if (is_finished) {
		return;
	}
	cv::Mat laplacian = (cv::Mat_<double>(3, 3) <<
		-1, -1, -1,
		-1,  8, -1,
		-1, -1, -1);
	cv::Mat edge = convolve(laplacian, image_input);
	cv::addWeighted(image_input, 1.0, edge, alpha, 0.0, image_output);
	is_wrong = false;
	is_finished = true;
}
bool sharpen::is_muiti_input()
{
	return false;
}
void sharpen::get_input_image(cv::Mat image)
{
	image_input = image;
	is_inputed = legal_check();
}
cv::Mat sharpen::get_output_image()
{
	return image_output;
}
std::string sharpen::parameter_return()
{
	return "alpha: "+std::to_string(alpha);
}
bool sharpen::legal_check()
{
	if (image_input.empty()) {
		is_wrong = true;
		error_message = "输入图像为空";
		return false;
	}
	is_wrong = false;
	return true;
}
void sharpen::load_parameter(const std::string& params) {
	size_t pos = params.find(": ");
	if (pos != std::string::npos) {
		alpha = std::stod(params.substr(pos + 2));
	}
}