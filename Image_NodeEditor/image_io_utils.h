#pragma once

#include <QByteArray>
#include <QFile>
#include <QString>
#include <opencv2/opencv.hpp>
#include <string>
#include <vector>

inline std::string qstring_to_utf8_string(const QString& text) {
	QByteArray utf8 = text.toUtf8();
	return std::string(utf8.constData(), static_cast<size_t>(utf8.size()));
}

inline QString utf8_string_to_qstring(const std::string& text) {
	return QString::fromUtf8(text.c_str());
}

inline cv::Mat imread_utf8_path(const std::string& path, int flags = cv::IMREAD_COLOR) {
	QFile file(QString::fromUtf8(path.c_str()));
	if (!file.open(QIODevice::ReadOnly)) {
		return cv::Mat();
	}

	QByteArray data = file.readAll();
	std::vector<uchar> buffer(data.begin(), data.end());
	return cv::imdecode(buffer, flags);
}

inline bool imwrite_utf8_path(const std::string& path, const cv::Mat& image) {
	std::vector<uchar> buffer;
	if (!cv::imencode(".png", image, buffer)) {
		return false;
	}

	QFile file(QString::fromUtf8(path.c_str()));
	if (!file.open(QIODevice::WriteOnly)) {
		return false;
	}

	qint64 written = file.write(reinterpret_cast<const char*>(buffer.data()),
		static_cast<qint64>(buffer.size()));
	return written == static_cast<qint64>(buffer.size());
}
