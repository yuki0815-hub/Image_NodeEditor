#include"edge.h"

static int normalize_neighborhood_size(int size) {
	if (size < 3) size = 3;
	if (size > 31) size = 31;
	if (size % 2 == 0) size++;
	if (size > 31) size = 31;
	return size;
}

static double normalize_threshold_scale(double scale) {
	if (scale < 0.5) scale = 0.5;
	if (scale > 3.0) scale = 3.0;
	return scale;
}

static bool parse_int_param(const std::string& params, const std::string& key, int& value) {
	size_t pos = params.find(key);
	if (pos == std::string::npos) return false;
	pos = params.find(':', pos);
	if (pos == std::string::npos) return false;
	value = std::stoi(params.substr(pos + 1));
	return true;
}

static bool parse_double_param(const std::string& params, const std::string& key, double& value) {
	size_t pos = params.find(key);
	if (pos == std::string::npos) return false;
	pos = params.find(':', pos);
	if (pos == std::string::npos) return false;
	value = std::stod(params.substr(pos + 1));
	return true;
}

edge::edge() :node("edge" + std::to_string(get_random())) {
	neighborhood_size = 3;
	threshold_scale = 1.5;
}
edge::edge(std::string id) :node(id) {
	neighborhood_size = 3;
	threshold_scale = 1.5;
}
void edge::draw_node() {}
std::string edge::get_description() { return "\u68C0\u6D4B\u56FE\u50CF\u8FB9\u7F18\uFF0C\u63D0\u53D6\u8F6E\u5ED3\u4FE1\u606F"; }
void edge::set_parameter() {
	//设置参数界面，设置自适应阈值邻域大小
}
void edge::process_image() {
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
	int radius = normalize_neighborhood_size(neighborhood_size) / 2;
	image_output = cv::Mat(rows, cols, CV_8UC1);
	cv::Mat edge_strength(rows, cols, CV_32FC1);

	// Sobel Gx kernel:  [-1  0  1]
	//                   [-2  0  2]
	//                   [-1  0  1]
	// Sobel Gy kernel:  [-1 -2 -1]
	//                   [ 0  0  0]
	//                   [ 1  2  1]
	int gx_k[3][3] = { {-1, 0, 1}, {-2, 0, 2}, {-1, 0, 1} };
	int gy_k[3][3] = { {-1, -2, -1}, {0, 0, 0}, {1, 2, 1} };

	for (int y = 0; y < rows; y++) {
		for (int x = 0; x < cols; x++) {
			int gx = 0, gy = 0;
			for (int ky = -1; ky <= 1; ky++) {
				for (int kx = -1; kx <= 1; kx++) {
					int sy = y + ky;
					int sx = x + kx;
					sy = sy < 0 ? 0 : (sy >= rows ? rows - 1 : sy);
					sx = sx < 0 ? 0 : (sx >= cols ? cols - 1 : sx);
					int p = image_input.at<uchar>(sy, sx);
					gx += gx_k[ky + 1][kx + 1] * p;
					gy += gy_k[ky + 1][kx + 1] * p;
				}
			}
			double mag = std::sqrt(static_cast<double>(gx * gx + gy * gy));
			edge_strength.at<float>(y, x) = static_cast<float>(mag);
		}
	}

	for (int y = 0; y < rows; y++) {
		for (int x = 0; x < cols; x++) {
			double local_sum = 0.0;
			int count = 0;
			// 使用 N*N 邻域内的 Sobel 梯度均值作为自适应阈值
			for (int ky = -radius; ky <= radius; ky++) {
				for (int kx = -radius; kx <= radius; kx++) {
					int sy = y + ky;
					int sx = x + kx;
					sy = sy < 0 ? 0 : (sy >= rows ? rows - 1 : sy);
					sx = sx < 0 ? 0 : (sx >= cols ? cols - 1 : sx);
					local_sum += edge_strength.at<float>(sy, sx);
					count++;
				}
			}
			double threshold = (local_sum / count) * threshold_scale;
			image_output.at<uchar>(y, x) = (edge_strength.at<float>(y, x) > threshold) ? 255 : 0;
		}
	}

	is_wrong = false;
	is_finished = true;
}
bool edge::is_muiti_input() {
	return false;
}
void edge::get_input_image(cv::Mat image) {
	image_input = image;
	is_inputed = legal_check();
}
cv::Mat edge::get_output_image() {
	return image_output;
}
std::string edge::parameter_return() {
	return "neighborhood_size:" + std::to_string(neighborhood_size)
		+ ", threshold_scale:" + std::to_string(threshold_scale);
}
bool edge::legal_check() {
	if (image_input.empty()) {
		is_wrong = true;
		error_message = "输入图像为空";
		return false;
	}
	if (image_input.channels() != 1) {
		is_wrong = true;
		error_message = "边缘检测仅支持灰度图";
		return false;
	}
	is_wrong = false;
	return true;
}
void edge::load_parameter(const std::string& params) {
	int parsed_size = neighborhood_size;
	if (parse_int_param(params, "neighborhood_size", parsed_size)) {
		neighborhood_size = normalize_neighborhood_size(parsed_size);
	}
	else {
		size_t pos = params.find(':');
		if (pos != std::string::npos) {
			neighborhood_size = normalize_neighborhood_size(std::stoi(params.substr(pos + 1)));
		}
	}

	double parsed_scale = threshold_scale;
	if (parse_double_param(params, "threshold_scale", parsed_scale)) {
		threshold_scale = normalize_threshold_scale(parsed_scale);
	}
}
