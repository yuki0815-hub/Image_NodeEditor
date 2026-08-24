#include "Image_NodeEditor.h"
#include "flow_manager.h"
#include <opencv2/highgui.hpp>
#include <QtWidgets/QApplication>
#include <QtCore/QCoreApplication>
#include <string>
#include <windows.h>

// 将 Windows 命令行参数从本地编码（GBK）转为 UTF-8
static std::string local_to_utf8(const char* str) {
    int wlen = MultiByteToWideChar(CP_ACP, 0, str, -1, nullptr, 0);
    if (wlen <= 0) return str;
    std::wstring wstr(wlen - 1, 0);
    MultiByteToWideChar(CP_ACP, 0, str, -1, &wstr[0], wlen);
    int ulen = WideCharToMultiByte(CP_UTF8, 0, wstr.c_str(), -1, nullptr, 0, nullptr, nullptr);
    if (ulen <= 0) return str;
    std::string result(ulen - 1, 0);
    WideCharToMultiByte(CP_UTF8, 0, wstr.c_str(), -1, &result[0], ulen, nullptr, nullptr);
    return result;
}

int main(int argc, char* argv[])
{
    bool no_gui = false;
    std::string workflow_file;
    std::string input_override, output_override;
    for (int i = 1; i < argc; i++) {
        std::string arg(argv[i]);
        if (arg == "--no-gui")              no_gui = true;
        else if (arg == "--workflow" && i + 1 < argc)
            workflow_file = local_to_utf8(argv[++i]);
        else if (arg == "--input" && i + 1 < argc)
            input_override = local_to_utf8(argv[++i]);
        else if (arg == "--output" && i + 1 < argc)
            output_override = local_to_utf8(argv[++i]);
    }

    // GUI模式：尽早关闭控制台
    if (!no_gui) {
        FreeConsole();
    }

    if (no_gui && !workflow_file.empty()) {
        SetConsoleOutputCP(65001);
        QCoreApplication app(argc, argv);
        flow_manager mgr;
        mgr.act_workflows_from_json(workflow_file, input_override, output_override);
        std::cout << "按任意键退出..." << std::endl;
        cv::waitKey(0);
        cv::destroyAllWindows();
        return 0;
    }

    QApplication app(argc, argv);
    Image_NodeEditor window;
    window.show();
    return app.exec();
}
