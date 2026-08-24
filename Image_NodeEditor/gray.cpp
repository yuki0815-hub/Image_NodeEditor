#include"gray.h"

gray::gray():node("gray" + std::to_string(get_random())) {}
gray::gray(std::string id) : node(id) {}


void gray::draw_node() {}

std::string gray::get_description() { return "\u5C06\u5F69\u8272\u56FE\u50CF\u8F6C\u6362\u4E3A\u7070\u5EA6\u56FE"; }

void gray::set_parameter() {}
std::string gray::parameter_return() { return ""; }

void gray::process_image() {
	if (!is_inputed) {
		is_wrong = true;
		error_message = "节点未输入";
		return;
	}
	if (is_finished) {
		return;
	}
	cv::cvtColor(image_input, image_output, cv::COLOR_BGR2GRAY);
	is_wrong = false;
	is_finished = true;
}
bool gray::is_muiti_input() { return false; }
void gray::get_input_image(cv::Mat image) {
	image_input = image;
	is_inputed = legal_check();
}
cv::Mat gray::get_output_image() {
	return image_output;
}
bool gray::legal_check() {
	if (image_input.empty()) {
		is_wrong = true;
		error_message = "输入图像为空";
		return false;
	}
	if (image_input.channels() != 3) {
		is_wrong = true;
		error_message = "灰度化仅支持彩色图";
		return false;
	}
	is_wrong = false;
	return true;
}