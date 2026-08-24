#include"imageread.h"
#include"image_io_utils.h"
#include<QFileDialog>
#include<QString>


imageread::imageread():node("imageread" + std::to_string(get_random())) {}
imageread::imageread(std::string id) : node(id) {}
void imageread::draw_node() {}

std::string imageread::get_description() { return "\u8BFB\u53D6\u56FE\u7247\u6587\u4EF6\uFF0C\u4F5C\u4E3A\u5DE5\u4F5C\u6D41\u7684\u8F93\u5165\u6E90"; }
void imageread::set_parameter() {
	QString file_path = QFileDialog::getOpenFileName(
		nullptr,
		"选择图片文件",
		"",
		"Image Files (*.png *.jpg *.jpeg *.bmp *.tiff *.tif *.webp)"
	);
	if (!file_path.isEmpty()) {
		image_path = qstring_to_utf8_string(file_path);
	}
}
bool imageread::is_muiti_input() {
	return false;
}
void imageread::get_input_image(cv::Mat image) {
	is_wrong = true;
	error_message = "imageread不接受输入";
}
cv::Mat imageread::get_output_image() {
	return image_output;
}
std::string imageread::parameter_return() {
	return image_path;
}
bool imageread::legal_check() {
	is_wrong = false;
	return true;
}
void imageread::process_image() {
	if(is_finished) {
		return;
	}
	if (image_path.empty()) {
		is_wrong = true;
		error_message = "未设置图片路径";
		return;
	}
	image_output = imread_utf8_path(image_path);
	if (image_output.empty()) {
		is_wrong = true;
		error_message = "无法读取图片: " + image_path;
	}
	else {
		is_wrong = false;
		is_finished = true;
	}
}
void imageread::load_parameter(const std::string& params) {
	image_path = params;
}
