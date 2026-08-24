#include "tailor.h"
#include<sstream>

tailor::tailor():node("tailor"+ std::to_string(get_random())) {
	x_left = 0.0;
	x_right = 0.0;
	y_up = 0.0;
	y_down = 0.0;
}
tailor::tailor(std::string id):node(id) {
	x_left = 0.0;
	x_right = 0.0;
	y_up = 0.0;
	y_down = 0.0;
}
bool tailor::is_muiti_input() {
	return false;
}
void tailor::get_input_image(cv::Mat image) {
	image_input = image;
	is_inputed = legal_check();
}
bool tailor::legal_check() {
	if (image_input.empty()) {
		is_wrong = true;
		error_message = "输入图像为空";
		return false;
	}
	is_wrong = false;
	return true;
}
cv::Mat tailor::get_output_image() {
	return image_output;
}
void tailor::draw_node() {}

std::string tailor::get_description() { return "\u5BF9\u56FE\u50CF\u8FDB\u884C\u88C1\u526A\uFF0C\u4ECE\u56DB\u8FB9\u5411\u5185\u7F29\u8FDB\u6307\u5B9A\u6BD4\u4F8B"; }

void tailor::set_parameter() {
	//参数设置界面，设置四条边缩进比例
}
void tailor::process_image() {
	if (!is_inputed) {
		is_wrong = true;
		error_message = "节点未输入";
		return;
	}
	if (is_finished) {
		return;
	}
	int left   = static_cast<int>(x_left  * image_input.cols);
	int right  = static_cast<int>(x_right * image_input.cols);
	int top    = static_cast<int>(y_up    * image_input.rows);
	int bottom = static_cast<int>(y_down  * image_input.rows);
	int w = image_input.cols - left - right;
	int h = image_input.rows - top - bottom;
	if (w <= 0 || h <= 0) {
		is_wrong = true;
		error_message = "裁剪区域无效：缩进比例过大导致图像尺寸为零或负";
		return;
	}
	cv::Rect crop_rect(left, top, w, h);
	image_output = image_input(crop_rect).clone();
	is_wrong = false;
	is_finished = true;
}
std::string tailor::parameter_return() {
	return "x_left: " + std::to_string(x_left) + "\n" +
		"x_right: " + std::to_string(x_right) + "\n" +
		"y_up: " + std::to_string(y_up) + "\n" +
		"y_down: " + std::to_string(y_down) + "\n";
}
void tailor::load_parameter(const std::string& params) {
	std::istringstream iss(params);
	std::string line;
	while (std::getline(iss, line)) {
		if (line.empty()) continue;
		size_t pos = line.find(": ");
		if (pos == std::string::npos) continue;
		double val = std::stod(line.substr(pos + 2));
		if (line.find("x_left") != std::string::npos) x_left = val;
		else if (line.find("x_right") != std::string::npos) x_right = val;
		else if (line.find("y_up") != std::string::npos) y_up = val;
		else if (line.find("y_down") != std::string::npos) y_down = val;
	}
}