#include"hue.h"

hue::hue() :node("hue" + std::to_string(get_random())) {
	hue_angle = 0;
}
hue::hue(std::string id) :node(id) {
	hue_angle = 0;
}
void hue::draw_node() {}
std::string hue::get_description() { return "\u8C03\u6574\u56FE\u50CF\u8272\u76F8\uFF0C\u6539\u53D8\u56FE\u50CF\u6574\u4F53\u8272\u8C03"; }
void hue::set_parameter() {
	//设置参数界面，设置色相偏移角度
}
void hue::process_image() {
	if (!is_inputed) {
		is_wrong = true;
		error_message = "节点未输入";
		return;
	}
	if (is_finished) {
		return;
	}

	// 1. BGR → HSV
	cv::Mat hsv;
	cv::cvtColor(image_input, hsv, cv::COLOR_BGR2HSV);

	// 2. H_new = (H + offset) mod 180  (OpenCV H ∈ [0, 180))
	int offset = static_cast<int>(hue_angle / 2.0) % 180;
	for (int y = 0; y < hsv.rows; y++) {
		for (int x = 0; x < hsv.cols; x++) {
			uchar& h = hsv.at<cv::Vec3b>(y, x)[0];
			h = (h + offset) % 180;
		}
	}

	// 3. HSV → BGR
	cv::cvtColor(hsv, image_output, cv::COLOR_HSV2BGR);
	is_wrong = false;
	is_finished = true;
}
bool hue::is_muiti_input() {
	return false;
}
void hue::get_input_image(cv::Mat image) {
	image_input = image;
	is_inputed = legal_check();
}
cv::Mat hue::get_output_image() {
	return image_output;
}
std::string hue::parameter_return() {
	return "hue angle: " + std::to_string(hue_angle);
}
bool hue::legal_check() {
	if (image_input.empty()) {
		is_wrong = true;
		error_message = "输入图像为空";
		return false;
	}
	if (image_input.channels() != 3) {
		is_wrong = true;
		error_message = "色相调整仅支持彩色图像";
		return false;
	}
	is_wrong = false;
	return true;
}
void hue::load_parameter(const std::string& params) {
	size_t pos = params.find(": ");
	if (pos != std::string::npos) {
		hue_angle = std::stod(params.substr(pos + 2));
	}
}