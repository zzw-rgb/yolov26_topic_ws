#include <QApplication>
#include <QWidget>
#include <QLabel>
#include <QVBoxLayout>

int main(int argc, char *argv[])
{
    // 1. 初始化 Qt 应用
    QApplication app(argc, argv);

    // 2. 创建主窗口
    QWidget window;
    window.setWindowTitle("Qt 测试窗口");
    window.resize(400, 300);

    // 3. 创建标签控件，显示测试文字
    QLabel *label = new QLabel("Qt 环境配置成功！", &window);
    label->setAlignment(Qt::AlignCenter);
    label->setStyleSheet("font-size: 20px; color: #2196F3;");

    // 4. 创建布局，放置标签
    QVBoxLayout *layout = new QVBoxLayout(&window);
    layout->addWidget(label);

    // 5. 显示窗口
    window.show();

    // 6. 运行 Qt 应用主循环
    return app.exec();
}
