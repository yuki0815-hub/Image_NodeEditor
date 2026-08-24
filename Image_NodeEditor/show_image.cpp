#include"show_image.h"

show_image::show_image() :node("show_image" + std::to_string(get_random())) {}
show_image::show_image(std::string id) : node(id) {}


void show_image::draw_node() {}

std::string show_image::get_description() { return "\u5728\u7A97\u53E3\u4E2D\u5B9E\u65F6\u663E\u793A\u5F53\u524D\u56FE\u50CF"; }

void show_image::set_parameter() {}
void show_image::process_image() {
	if (!is_inputed) {
		is_wrong = true;
		error_message = "节点未输入";
		return;
	}
	cv::imshow(node_id, image_input);
	cv::waitKey(1);
	is_wrong = false;
	is_finished = true;
}
bool show_image::is_muiti_input() {
	return false;
}
void show_image::get_input_image(cv::Mat image) {
	image_input = image;
	is_inputed = legal_check();
}
cv::Mat show_image::get_output_image() {
	is_wrong = true;
	error_message = "show_image不提供输出";
	return cv::Mat();
}
std::string show_image::parameter_return() {
	return "";
}
bool show_image::legal_check() {
	if (image_input.empty()) {
		is_wrong = true;
		error_message = "输入图像为空";
		return false;
	}
	is_wrong = false;
	return true;
}