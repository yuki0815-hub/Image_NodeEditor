#include"spin.h"

spin::spin() :node("spin" + std::to_string(get_random())) {
	angle = 0.0;
	fill_color = cv::Scalar(0, 0, 0);
}
spin::spin(std::string id) : node(id) {
	angle = 0.0;
	fill_color = cv::Scalar(0, 0, 0);
}

void spin::draw_node() {}

std::string spin::get_description() { return "\u5BF9\u56FE\u50CF\u8FDB\u884C\u65CB\u8F6C\u53D8\u6362\uFF0C\u53EF\u8BBE\u7F6E\u65CB\u8F6C\u89D2\u5EA6\u548C\u586B\u5145\u8272"; }

void spin::set_parameter() {
	//参数设置界面，获取旋转角度和填充色参数
}
bool spin::is_muiti_input() {
	return false;
}
void spin::get_input_image(cv::Mat image) {
	image_input = image;
	is_inputed = legal_check();
}
cv::Mat spin::get_output_image() {
	return image_output;
}
bool spin::legal_check() {
	if (image_input.empty()) {
		is_wrong = true;
		error_message = "输入图像为空";
		return false;
	}
	is_wrong = false;
	return true;
}
void spin::process_image() {
	if (!is_inputed) {
		is_wrong = true;
		error_message = "节点未输入";
		return;
	}
	if (is_finished) {
		return;
	}
	double rad = angle * CV_PI / 180.0;
	double cos_a = std::abs(std::cos(rad));
	double sin_a = std::abs(std::sin(rad));
	int w = image_input.cols;
	int h = image_input.rows;
	int new_w = static_cast<int>(w * cos_a + h * sin_a);
	int new_h = static_cast<int>(w * sin_a + h * cos_a);

	cv::Point2f center(w / 2.0f, h / 2.0f);
	cv::Mat rotation_matrix = cv::getRotationMatrix2D(center, angle, 1.0);
	rotation_matrix.at<double>(0, 2) += (new_w - w) / 2.0;
	rotation_matrix.at<double>(1, 2) += (new_h - h) / 2.0;

	cv::warpAffine(image_input, image_output, rotation_matrix, cv::Size(new_w, new_h),
		cv::INTER_LINEAR, cv::BORDER_CONSTANT, fill_color);
	is_wrong = false;
	is_finished = true;
}
std::string spin::parameter_return() {
	return "旋转角度: " + std::to_string(angle) + " 填充色: (" + std::to_string(fill_color[0]) + ", " + std::to_string(fill_color[1]) + ", " + std::to_string(fill_color[2]) + ")";
}
void spin::load_parameter(const std::string& params) {
	size_t num_start = params.find(": ") + 2;
	size_t num_end = params.find(" 填充色");
	if (num_start != std::string::npos && num_end != std::string::npos) {
		angle = std::stod(params.substr(num_start, num_end - num_start));
	}
	size_t lp = params.find('(', num_end);
	size_t c1 = params.find(',', lp);
	size_t c2 = params.find(',', c1 + 1);
	size_t rp = params.find(')', c2);
	if (lp != std::string::npos && c1 != std::string::npos && c2 != std::string::npos && rp != std::string::npos) {
		int b = std::stoi(params.substr(lp + 1, c1 - lp - 1));
		int g = std::stoi(params.substr(c1 + 2, c2 - c1 - 2));
		int r = std::stoi(params.substr(c2 + 2, rp - c2 - 2));
		fill_color = cv::Scalar(b, g, r);
	}
}