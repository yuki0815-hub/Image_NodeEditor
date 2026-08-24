#include"slur.h"

slur::slur() :node("slur"+std::to_string(get_random())) {
	kernel_size = 3;
}
slur::slur(std::string id) :node(id) {
	kernel_size = 3;
}
void slur::draw_node() {}
std::string slur::get_description() { return "\u5BF9\u56FE\u50CF\u8FDB\u884C\u6A21\u7CCA\u5904\u7406\uFF0C\u4F7F\u7528\u9AD8\u65AF\u6A21\u7CCA"; }
void slur::set_parameter() {
	//参数设置界面，可以设置卷积核的大小
}
void slur::process_image() {
	if (!is_inputed) {
		is_wrong = true;
		error_message = "节点未输入";
		return;
	}
	if (is_finished) {
		return;
	}
	int k = kernel_size;
	if (k % 2 == 0 || k < 3) {
		is_wrong = true;
		error_message = "卷积核大小必须为大于等于3的奇数";
		return;
	}

	// 1. sigma = (k - 1) / 6
	double sigma = (k - 1.0) / 6.0;
	int r = k / 2;

	// 2. 生成高斯核: G(i,j) = exp(-(i²+j²)/(2σ²))
	cv::Mat kernel(k, k, CV_64F);
	double sum = 0.0;
	for (int i = -r; i <= r; i++) {
		for (int j = -r; j <= r; j++) {
			double val = std::exp(-(i * i + j * j) / (2.0 * sigma * sigma));
			kernel.at<double>(i + r, j + r) = val;
			sum += val;
		}
	}

	// 3. 归一化: 核(i,j) = G(i,j) / ΣG
	for (int i = 0; i < k; i++) {
		for (int j = 0; j < k; j++) {
			kernel.at<double>(i, j) /= sum;
		}
	}

	// 4. 卷积
	image_output = convolve(kernel, image_input);
	is_wrong = false;
	is_finished = true;
}
bool slur::is_muiti_input() {
	return false;
}
void slur::get_input_image(cv::Mat image) {
	image_input = image;
	is_inputed = legal_check();
}
cv::Mat slur::get_output_image() {
	return image_output;
}
std::string slur::parameter_return() {
	return "kernel size: " + std::to_string(kernel_size);
}
bool slur::legal_check() {
	if (image_input.empty()) {
		is_wrong = true;
		error_message = "输入图像为空";
		return false;
	}
	is_wrong = false;
	return true;
}
void slur::load_parameter(const std::string& params) {
	size_t pos = params.find(": ");
	if (pos != std::string::npos) {
		kernel_size = std::stoi(params.substr(pos + 2));
	}
}