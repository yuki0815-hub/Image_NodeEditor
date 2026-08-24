#include"zoom.h"

zoom::zoom() :node("zoom" + std::to_string(get_random())), x_scale(1.0), y_scale(1.0) {}
zoom::zoom(std::string id) : node(id), x_scale(1.0), y_scale(1.0) {}

void zoom::draw_node() {}

std::string zoom::get_description() { return "\u5BF9\u56FE\u50CF\u8FDB\u884C\u7F29\u653E\u53D8\u6362\uFF0C\u652F\u6301\u6C34\u5E73\u548C\u5782\u76F4\u65B9\u5411\u72EC\u7ACB\u7F29\u653E"; }

void zoom::set_parameter() {
	//参数设置界面，后续补充
}

void zoom::process_image() {
	if (!is_inputed) {
		is_wrong = true;
		error_message = "节点未输入";
		return;
	}
	if (is_finished) {
		return;
	}
	int new_width = static_cast<int>(image_input.cols * x_scale);
	int new_height = static_cast<int>(image_input.rows * y_scale);
	if (new_width <= 0 || new_height <= 0) {
		is_wrong = true;
		error_message = "缩放比例导致尺寸无效";
		return;
	}
	cv::resize(image_input, image_output, cv::Size(new_width, new_height));
	is_wrong = false;
	is_finished = true;
}
bool zoom::is_muiti_input() {
	return false;
}
void zoom::get_input_image(cv::Mat image) {
	image_input = image;
	is_inputed = legal_check();
}
cv::Mat zoom::get_output_image() {
	return image_output;
}
bool zoom::legal_check() {
	if (image_input.empty()) {
		is_wrong = true;
		error_message = "输入图像为空";
		return false;
	}
	is_wrong = false;
	return true;
}
std::string zoom::parameter_return() {
	return "x_scale: " + std::to_string(x_scale) + ", y_scale: " + std::to_string(y_scale);
}
void zoom::load_parameter(const std::string& params) {
	size_t xp = params.find("x_scale: ");
	size_t comma = params.find(',');
	size_t yp = params.find("y_scale: ");
	if (xp != std::string::npos && comma != std::string::npos && yp != std::string::npos) {
		x_scale = std::stod(params.substr(xp + 9, comma - xp - 9));
		y_scale = std::stod(params.substr(yp + 9));
	}
}