#include"mask.h"

mask::mask() :node("mask" + std::to_string(get_random())) {
	input_num = 0;
}
mask::mask(std::string id) : node(id) {
	input_num = 0;
}

void mask::draw_node() {}

std::string mask::get_description() { return "\u5C06\u591A\u5F20\u8F93\u5165\u56FE\u50CF\u6309\u8499\u7248\u8FDB\u884C\u6DF7\u5408\u5408\u6210"; }

void mask::set_parameter() {}
std::string mask::parameter_return() { return ""; }

void mask::process_image() {
	if (!is_inputed) {
		return;
	}
	if (is_finished) {
		return;
	}
	
	// 蒙版归一化到 [0, 1]
	cv::Mat mask_f;
	image_mask.convertTo(mask_f, CV_32F, 1.0 / 255.0);

	// image1 和 image2 转浮点
	cv::Mat img1_f, img2_f;
	image1.convertTo(img1_f, CV_32F);
	iamge2.convertTo(img2_f, CV_32F);

	// result = mask × image1 + (1 - mask) × image2
	cv::Mat result_f;
	int ch = image1.channels();
	if (ch == 1) {
		result_f = mask_f.mul(img1_f) + (1.0 - mask_f).mul(img2_f);
	}
	else {
		std::vector<cv::Mat> img1_ch, img2_ch, out_ch(ch);
		cv::split(img1_f, img1_ch);
		cv::split(img2_f, img2_ch);
		for (int c = 0; c < ch; c++) {
			out_ch[c] = mask_f.mul(img1_ch[c]) + (1.0 - mask_f).mul(img2_ch[c]);
		}
		cv::merge(out_ch, result_f);
	}

	result_f.convertTo(image_output, CV_8U);
	is_wrong = false;
	is_finished = true;
}
bool mask::is_muiti_input() {
	return true;
}
void mask::get_input_image(cv::Mat image) {
	if (input_num < 3) {
		mask_image[input_num] = image;
		input_num++;
	}
	if (input_num == 3) {
		input_check();
	}
}
void mask::input_check() {
	if (!legal_check()) {
		return;
	}
	if (mask_image[0].channels() == 1) {
		image_mask = mask_image[0];
		image1 = mask_image[1];
		iamge2 = mask_image[2];
	}
	else if (mask_image[1].channels() == 1) {
		image_mask = mask_image[1];
		image1 = mask_image[0];
		iamge2 = mask_image[2];
	}
	else if (mask_image[2].channels() == 1) {
		image_mask = mask_image[2];
		image1 = mask_image[1];
		iamge2 = mask_image[0];
	}
	is_inputed = true;
}
bool mask::legal_check() {
	cv::Mat& img1 = mask_image[0];
	cv::Mat& img2 = mask_image[1];
	cv::Mat& img3 = mask_image[2];

	if (img1.size() != img2.size() || img1.size() != img3.size()) {
		is_wrong = true;
		error_message = "三张图片尺寸不一致";
		return false;
	}

	int ch[3] = { img1.channels(), img2.channels(), img3.channels() };
	int gray_count = 0, color_count = 0;
	for (int i = 0; i < 3; i++) {
		if (ch[i] == 1) gray_count++;
		else if (ch[i] == 3) color_count++;
	}

	if (gray_count == 3 || (gray_count == 1 && color_count == 2)) {
		is_wrong = false;
		return true;
	}

	is_wrong = true;
	error_message = "输入格式不合法：需全为灰度图，或一张灰度蒙版+两张彩色图";
	return false;
}
cv::Mat mask::get_output_image() {
	return image_output;
}

void mask::reset_state() {
	node::reset_state();
	for (int i = 0; i < 3; i++) {
		mask_image[i] = cv::Mat();
	}
	image1 = cv::Mat();
	iamge2 = cv::Mat();
	image_mask = cv::Mat();
	input_num = 0;
}