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

    setStyleSheet(R"CSS(
        QWidget {
            font-size: 13px;
        }
        QLabel#PanelTitle {
            color: #f4f7fb;
            font-weight: 700;
        }
        QComboBox, QPushButton, QToolButton {
            background: #222832;
            border: 1px solid #3a4350;
            border-radius: 5px;
            color: #e8ecf1;
            min-height: 26px;
            padding: 4px 10px;
        }
        QComboBox:hover, QPushButton:hover, QToolButton:hover {
            border-color: #5b6b80;
            background: #28303b;
        }
        QPushButton:pressed, QToolButton:pressed {
            background: #1b212a;
        }
        QPushButton:disabled, QToolButton:disabled {
            color: #6f7a89;
            background: #181d24;
            border-color: #2a3039;
        }
        QComboBox::drop-down {
            border: 0;
            width: 22px;
        }
        QComboBox QAbstractItemView {
            background: #151a21;
            border: 1px solid #3a4350;
            color: #e8ecf1;
            selection-background-color: #2f5f9f;
        }
        QTabWidget::pane {
            border: 1px solid #2a3039;
            top: -1px;
        }
        QTabBar::tab {
            background: #191f27;
            border: 1px solid #2a3039;
            color: #aeb9c7;
            padding: 7px 14px;
        }
        QTabBar::tab:selected {
            background: #222832;
            color: #ffffff;
            border-bottom-color: #222832;
        }
        QSplitter::handle {
            background: #1c222b;
        }
    )CSS");
}
