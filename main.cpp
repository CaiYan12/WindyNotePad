#include "WindyNotePad.h"
#include <QApplication>

int main(int argc, char *argv[])
{
    QApplication a(argc, argv);
    WindyNotePad w;
    w.show();
    return a.exec();
}