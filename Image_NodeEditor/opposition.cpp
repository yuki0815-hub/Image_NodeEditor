#include"opposition.h"

opposition::opposition():node("opposition" + std::to_string(get_random())) {}
opposition::opposition(std::string id) : node(id) {}


void opposition::draw_node() {}

std::string opposition::get_description() { return "\u5BF9\u56FE\u50CF\u8FDB\u884C\u53CD\u8272\u5904\u7406\uFF0C\u751F\u6210\u8D1F\u7247\u6548\u679C"; }

void opposition::set_parameter() {}
std::string opposition::parameter_return() {return "";}

void opposition::process_image() {
	if (!is_inputed) {
		is_wrong = true;
		error_message = "节点未输入";
		return;
	}
	if (is_finished) {
		return;
	}
	cv::bitwise_not(image_input, image_output);
	is_wrong = false;
	is_finished = true;
}
bool opposition::is_muiti_input() { return false; }
void opposition::get_input_image(cv::Mat image) {
	image_input = image;
	is_inputed = legal_check();
}
cv::Mat opposition::get_output_image() {
	return image_output;
}
bool opposition::legal_check() {
	if (image_input.empty()) {
		is_wrong = true;
		error_message = "输入图像为空";
		return false;
	}
	is_wrong = false;
	return true;
}