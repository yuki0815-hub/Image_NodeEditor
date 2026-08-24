#include"imagederive.h"
#include"image_io_utils.h"
#include<QFileDialog>
#include<QString>
#include<chrono>
#include<iomanip>
#include<sstream>

imagederive::imagederive():node("imagederive" + std::to_string(get_random())) {}
imagederive::imagederive(std::string id) : node(id) {}

void imagederive::draw_node() {}

std::string imagederive::get_description() { return "\u5C06\u5904\u7406\u7ED3\u679C\u5BFC\u51FA\u4E3A\u56FE\u7247\u6587\u4EF6\u5230\u6307\u5B9A\u6587\u4EF6\u5939"; }

void imagederive::set_parameter() {
	QString dir_path = QFileDialog::getExistingDirectory(
		nullptr,
		"选择导出文件夹",
		""
	);
	if (!dir_path.isEmpty()) {
		export_path = qstring_to_utf8_string(dir_path);
	}
}
bool imagederive::is_muiti_input() {
	return false;
}
void imagederive::get_input_image(cv::Mat image) {
	image_input = image;
	is_inputed = legal_check();
}
std::string imagederive::parameter_return() {
	return export_path;
}
void imagederive::process_image() {
	if (!is_inputed) {
		is_wrong = true;
		error_message = "节点未输入";
		return;
	}
	if (export_path.empty()) {
		is_wrong = true;
		error_message = "未设置导出路径";
		return;
	}
	// 生成时间戳确保文件名唯一，避免多次执行时覆盖
	auto now = std::chrono::system_clock::now();
	auto ms = std::chrono::duration_cast<std::chrono::milliseconds>(now.time_since_epoch()) % 1000;
	auto timer = std::chrono::system_clock::to_time_t(now);
	std::tm bt{};
	localtime_s(&bt, &timer);
	std::ostringstream oss;
	oss << std::put_time(&bt, "%Y%m%d_%H%M%S") << "_" << std::setfill('0') << std::setw(3) << ms.count();
	std::string file_path = export_path + "/" + node_id + "_" + oss.str() + ".png";
	if (imwrite_utf8_path(file_path, image_input)) {
		is_wrong = false;
		is_finished = true;
	}
	else {
		is_wrong = true;
		error_message = "导出失败: " + file_path;
	}
}
bool imagederive::legal_check() {
	if (image_input.empty()) {
		is_wrong = true;
		error_message = "输入图像为空";
		return false;
	}
	is_wrong = false;
	return true;
}
cv::Mat imagederive::get_output_image() {
	is_wrong = true;
	error_message = "imagederive不提供输出";
	return cv::Mat();
}
void imagederive::load_parameter(const std::string& params) {
	export_path = params;
}
