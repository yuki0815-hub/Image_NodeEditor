#include"autosize.h"
#include"image_io_utils.h"
#include<QFileDialog>
#include<QString>

autosize::autosize() :node("autosize" + std::to_string(get_random())) {}
autosize::autosize(std::string id) : node(id) {}

void autosize::draw_node() {}

std::string autosize::get_description() { return "\u5C06\u8F93\u5165\u56FE\u50CF\u7F29\u653E\u81F3\u4E0E\u53C2\u6570\u56FE\u7247\u76F8\u540C\u7684\u5C3A\u5BF8"; }

void autosize::set_parameter() {
	QString file_path = QFileDialog::getOpenFileName(
		nullptr,
		"\u9009\u62E9\u53C2\u8003\u5C3A\u5BF8\u56FE\u7247",
		"",
		"Image Files (*.png *.jpg *.jpeg *.bmp *.tiff *.tif *.webp)"
	);
	if (!file_path.isEmpty()) {
		ref_image_path = qstring_to_utf8_string(file_path);
		ref_image = imread_utf8_path(ref_image_path);
	}
}

void autosize::process_image() {
	if (!is_inputed) {
		is_wrong = true;
		error_message = "\u8282\u70B9\u672A\u8F93\u5165";
		return;
	}
	if (is_finished) {
		return;
	}
	if (ref_image_path.empty()) {
		is_wrong = true;
		error_message = "\u672A\u8BBE\u7F6E\u53C2\u8003\u56FE\u7247";
		return;
	}
	if (ref_image.empty()) {
		ref_image = imread_utf8_path(ref_image_path);
		if (ref_image.empty()) {
			is_wrong = true;
			error_message = "\u65E0\u6CD5\u8BFB\u53D6\u53C2\u8003\u56FE\u7247: " + ref_image_path;
			return;
		}
	}
	int target_width = ref_image.cols;
	int target_height = ref_image.rows;
	if (target_width <= 0 || target_height <= 0) {
		is_wrong = true;
		error_message = "\u53C2\u8003\u56FE\u7247\u5C3A\u5BF8\u65E0\u6548";
		return;
	}
	cv::resize(image_input, image_output, cv::Size(target_width, target_height));
	is_wrong = false;
	is_finished = true;
}

bool autosize::is_muiti_input() {
	return false;
}

void autosize::get_input_image(cv::Mat image) {
	image_input = image;
	is_inputed = legal_check();
}

cv::Mat autosize::get_output_image() {
	return image_output;
}

bool autosize::legal_check() {
	if (image_input.empty()) {
		is_wrong = true;
		error_message = "\u8F93\u5165\u56FE\u50CF\u4E3A\u7A7A";
		return false;
	}
	is_wrong = false;
	return true;
}

std::string autosize::parameter_return() {
	return ref_image_path;
}

void autosize::load_parameter(const std::string& params) {
	ref_image_path = params;
	if (!ref_image_path.empty()) {
		ref_image = imread_utf8_path(ref_image_path);
	}
}
