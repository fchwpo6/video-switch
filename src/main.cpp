#include <QApplication>

int main(int argc, char *argv[])
{
    QApplication app(argc, argv);
    app.setApplicationName("Video Switch");
    app.setApplicationVersion("1.0.0");
    // Stub — will wire up MainWindow in later task
    return app.exec();
}
