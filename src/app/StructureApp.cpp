#include "app/StructureApp.h"

#include <QColor>
#include <QPalette>
#include <QStyleFactory>

StructureApp::StructureApp(int& argc, char** argv)
    : QApplication(argc, argv)
{
    setApplicationName("Structure");
    setOrganizationName("LocalFirst");
    setApplicationVersion("0.1.0");
    applyDefaultStyle();
}

void StructureApp::applyDefaultStyle()
{
    setStyle(QStyleFactory::create("Fusion"));

    QPalette palette;
    palette.setColor(QPalette::Window, QColor(20, 23, 27));
    palette.setColor(QPalette::WindowText, QColor(232, 236, 241));
    palette.setColor(QPalette::Base, QColor(14, 17, 22));
    palette.setColor(QPalette::AlternateBase, QColor(26, 30, 36));
    palette.setColor(QPalette::ToolTipBase, QColor(36, 41, 48));
    palette.setColor(QPalette::ToolTipText, QColor(232, 236, 241));
    palette.setColor(QPalette::Text, QColor(232, 236, 241));
    palette.setColor(QPalette::Button, QColor(35, 40, 48));
    palette.setColor(QPalette::ButtonText, QColor(232, 236, 241));
    palette.setColor(QPalette::BrightText, QColor(255, 89, 89));
    palette.setColor(QPalette::Highlight, QColor(73, 145, 255));
    palette.setColor(QPalette::HighlightedText, QColor(255, 255, 255));
    setPalette(palette);

}
