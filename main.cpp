#include <QApplication>
#include "mainwindow.h"

int main(int argc, char *argv[])
{
    QApplication app(argc, argv);
    QApplication::setApplicationName("InnovationAttendance");
    QApplication::setOrganizationName("InnovationUniversity");
    QApplication::setStyle("Fusion");
    QApplication::setLayoutDirection(Qt::RightToLeft);

    QFont f = app.font();
    f.setPointSize(11);
    app.setFont(f);

    MainWindow w;
    w.showMaximized();
    return app.exec();
}
