#include"flow_manager.h"
#include<random>

// 通过节点ID判断是否为同一节点
bool node::is_same_node(node* other) {
	if (node_id == other->node_id) {
		return true;
	}
	return false;
}
std::string node::error_return() {
	return error_message;
}
bool node::get_is_wrong() {
	return is_wrong;
}
bool node::get_is_inputed() {
	return is_inputed;
}
std::string node::get_node_id() {
	return node_id;
}
// 默认构造，ID为"default"
node::node() {
	node_id = "default";
	is_wrong = false;
	is_finished = false;
	is_inputed = false;
	error_message = "";
	m_has_workflow = false;
}
// 带ID构造
node::node(std::string id) {
	node_id = id;
	is_wrong = false;
	is_finished = false;
	is_inputed = false;
	error_message = "";
	m_has_workflow = false;
}

// 重置运行时状态（保留参数）
void node::reset_state() {
	is_finished = false;
	is_wrong = false;
	is_inputed = false;
	image_input = cv::Mat();
	image_output = cv::Mat();
	error_message.clear();
}

// 生成1~100随机数
int get_random() {
	static std::random_device rd;
	static std::mt19937 gen(rd());
	static std::uniform_int_distribution<int> dist(1, 100);
	return dist(gen);
}
// 自定义卷积（边界钳位策略）
cv::Mat convolve(const cv::Mat& kernel, const cv::Mat& src) {
	int k_rows = kernel.rows;
	int k_cols = kernel.cols;
	int k_cx = k_cols / 2;
	int k_cy = k_rows / 2;
	cv::Mat dst(src.size(), src.type());

	for (int y = 0; y < src.rows; y++) {
		for (int x = 0; x < src.cols; x++) {
			for (int c = 0; c < src.channels(); c++) {
				double sum = 0.0;
				for (int ky = 0; ky < k_rows; ky++) {
					for (int kx = 0; kx < k_cols; kx++) {
						int sy = y + ky - k_cy;
						int sx = x + kx - k_cx;
						sy = sy < 0 ? 0 : (sy >= src.rows ? src.rows - 1 : sy);
						sx = sx < 0 ? 0 : (sx >= src.cols ? src.cols - 1 : sx);
						double kval = kernel.at<double>(ky, kx);
						double pval = static_cast<double>(src.at<uchar>(sy, sx * src.channels() + c));
						sum += kval * pval;
					}
				}
				dst.at<uchar>(y, x * src.channels() + c) = cv::saturate_cast<uchar>(sum);
			}
		}
	}
	return dst;
}
