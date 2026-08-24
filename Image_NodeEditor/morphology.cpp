#include"morphology.h"

morphology::morphology():node("morphology" + std::to_string(get_random())) {
	is_swell = true;
	kernel_size = 3;
	iteration_num = 0;
}
morphology::morphology(std::string id):node(id) {
	is_swell = true;
	kernel_size = 3;
	iteration_num = 0;
}
void morphology::draw_node() {}

std::string morphology::get_description() { return "\u5BF9\u56FE\u50CF\u8FDB\u884C\u5F62\u6001\u5B66\u5904\u7406\uFF0C\u652F\u6301\u81A8\u80C0\u548C\u8150\u8680\u64CD\u4F5C"; }

void morphology::set_parameter() {
	//参数设置界面，设置膨胀/腐蚀，卷积核大小，迭代次数
}
void morphology::process_image() {
	if (!is_inputed) {
		is_wrong = true;
		error_message = "节点未输入";
		return;
	}
	if (is_finished) {
		return;
	}

	int rows = image_input.rows;
	int cols = image_input.cols;
	int r = kernel_size / 2;

	image_output = image_input.clone();

	for (int iter = 0; iter < iteration_num; iter++) {
		cv::Mat result(rows, cols, CV_8UC1);
		cv::Mat src = image_output;

		for (int y = 0; y < rows; y++) {
			for (int x = 0; x < cols; x++) {
				uchar val = is_swell ? 0 : 255;
				for (int ky = -r; ky <= r; ky++) {
					for (int kx = -r; kx <= r; kx++) {
						int sy = y + ky;
						int sx = x + kx;
						sy = sy < 0 ? 0 : (sy >= rows ? rows - 1 : sy);
						sx = sx < 0 ? 0 : (sx >= cols ? cols - 1 : sx);
						uchar p = src.at<uchar>(sy, sx);
						if (is_swell) {
							if (p > val) val = p;
						}
						else {
							if (p < val) val = p;
						}
					}
				}
				result.at<uchar>(y, x) = val;
			}
		}

		image_output = result;
	}

	is_wrong = false;
	is_finished = true;
}
bool morphology::is_muiti_input() {
	return false;
}
void morphology::get_input_image(cv::Mat image) {
	image_input = image;
	is_inputed = legal_check();
}
cv::Mat morphology::get_output_image() {
	return image_output;
}
std::string morphology::parameter_return() {
	std::string parameter_info;
	if (is_swell) {
		parameter_info += "swell,";
	}
	else {
		parameter_info += "erode,";
	}
	parameter_info += std::to_string(kernel_size) + ",";
	parameter_info += std::to_string(iteration_num);
	return parameter_info;
}
bool morphology::legal_check() {
	if (image_input.empty()) {
		is_wrong = true;
		error_message = "输入图像为空";
		return false;
	}
	if (image_input.channels() != 1) {
		is_wrong = true;
		error_message = "形态学操作仅支持灰度图";
		return false;
	}
	is_wrong = false;
	return true;
}
void morphology::load_parameter(const std::string& params) {
	is_swell = (params.find("swell") != std::string::npos);
	size_t c1 = params.find(',');
	size_t c2 = params.find(',', c1 + 1);
	if (c1 != std::string::npos && c2 != std::string::npos) {
		kernel_size = std::stoi(params.substr(c1 + 1, c2 - c1 - 1));
		iteration_num = std::stoi(params.substr(c2 + 1));
	}
}