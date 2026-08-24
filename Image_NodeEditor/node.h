#pragma once
#include<string>
#include <opencv2/opencv.hpp>

// 节点基类 —— 所有图像处理节点的抽象接口
class node {
protected:
	std::string node_id;          // 节点唯一标识: "类型名+随机数"
	bool is_wrong;                // 处理是否出错
	bool is_finished;             // 是否已完成处理
	bool is_inputed;              // 是否已接收输入
	std::string error_message;    // 错误描述信息
	cv::Mat image_input;          // 输入图像
	cv::Mat image_output;         // 输出图像
	int canvas_x = 0;             // 画布X坐标
	int canvas_y = 0;             // 画布Y坐标
	bool m_has_workflow = false;  // 是否属于某个工作流
public:
	node();
	node(std::string id);
	bool is_same_node(node* other);
	bool get_is_wrong();
	bool get_is_inputed();
	std::string get_node_id();
	std::string error_return();
	int get_canvas_x() const { return canvas_x; }
	int get_canvas_y() const { return canvas_y; }
	void set_canvas_pos(int x, int y) { canvas_x = x; canvas_y = y; }
	bool get_has_workflow() const { return m_has_workflow; }
	void set_has_workflow(bool v) { m_has_workflow = v; }
	virtual void draw_node() = 0;                          // 绘制节点（当前未使用）
	virtual std::string get_description() = 0;             // 返回节点功能描述
	virtual void set_parameter() = 0;                      // 弹出参数设置界面
	virtual void process_image() = 0;                      // 执行图像处理
	virtual bool is_muiti_input() = 0;                     // 是否为多输入节点
	virtual void get_input_image(cv::Mat image) = 0;       // 接收输入图像
	virtual cv::Mat get_output_image() = 0;                // 获取输出图像
	virtual std::string parameter_return() = 0;            // 序列化参数为字符串
	virtual bool legal_check() = 0;                        // 输入合法性检查
	virtual void load_parameter(const std::string& params) {} // 从字符串反序列化参数
	virtual void reset_state();                            // 重置运行时状态
};
// 生成 1~100 的随机数，用于节点ID后缀
int get_random();
// 用自定义卷积核对图像进行卷积（边界钳位）
cv::Mat convolve(const cv::Mat& kernel, const cv::Mat& src);