#include"bright.h"

bright::bright():node("bright"+std::to_string(get_random())){
	bright_change = 0;
}
bright::bright(std::string id):node(id){
	bright_change = 0;
}
void bright::draw_node() {}

std::string bright::get_description() { return "\u8C03\u6574\u56FE\u50CF\u4EAE\u5EA6\uFF0C\u4F7F\u56FE\u50CF\u6574\u4F53\u53D8\u4EAE\u6216\u53D8\u6697"; }

void bright::set_parameter(){
	//参数设置界面，设置亮度偏移量
}
void bright::process_image() {
	if (!is_inputed) {
		is_wrong = true;
		error_message = "节点未输入";
		return;
	}
	if (is_finished) {
		return;
	}
	image_input.convertTo(image_output, -1, 1.0, bright_change);
	is_wrong = false;
	is_finished = true;
}
bool bright::is_muiti_input() {
	return false;
}
void bright::get_input_image(cv::Mat image) {
	image_input = image;
	is_inputed = legal_check();
}
cv::Mat bright::get_output_image() {
	return image_output;
}
std::string bright::parameter_return() {
	return "bright_change: " + std::to_string(bright_change);
}
bool bright::legal_check() {
	if (image_input.empty()) {
		is_wrong = true;
		error_message = "输入图像为空";
		return false;
	}
	is_wrong = false;
	return true;
}
void bright::load_parameter(const std::string& params) {
	size_t pos = params.find(": ");
	if (pos != std::string::npos) {
		bright_change = std::stod(params.substr(pos + 2));
	}
}