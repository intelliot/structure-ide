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
        QWidget#TopBar {
            background: #151a21;
            border: 1px solid #2a3039;
            border-radius: 8px;
        }
        QLabel#PanelTitle {
            color: #f4f7fb;
            font-weight: 700;
            letter-spacing: 0.04em;
        }
        QLabel#AppTitle {
            color: #ffffff;
            font-weight: 800;
        }
        QComboBox, QPushButton, QToolButton, QLineEdit {
            background: #222832;
            border: 1px solid #3a4350;
            border-radius: 7px;
            color: #e8ecf1;
            min-height: 34px;
            padding: 6px 12px;
        }
        QComboBox:hover, QPushButton:hover, QToolButton:hover, QLineEdit:hover {
            border-color: #5b6b80;
            background: #28303b;
        }
        QComboBox:focus, QPushButton:focus, QToolButton:focus, QLineEdit:focus {
            border-color: #00b86b;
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
            selection-background-color: #006b42;
        }
        QPushButton#PrimaryAction {
            background: #00b86b;
            border-color: #00b86b;
            color: #05140c;
            font-weight: 800;
            min-width: 124px;
        }
        QPushButton#PrimaryAction:hover {
            background: #00d17a;
            border-color: #00d17a;
        }
        QPushButton#PrimaryAction:pressed {
            background: #00a35f;
            border-color: #00a35f;
        }
        QPushButton#SecondaryAction {
            background: #202832;
            border-color: #526071;
            color: #f1f5f9;
            font-weight: 700;
            min-width: 108px;
        }
        QPushButton#SecondaryAction:hover {
            background: #27313d;
            border-color: #758397;
        }
        QPushButton#HintAction {
            background: #202832;
            border-color: #526071;
            color: #f1f5f9;
            font-weight: 700;
            min-width: 78px;
        }
        QPushButton#CompactAction {
            min-width: 64px;
        }
        QToolButton#SettingsAction {
            min-width: 84px;
        }
        QTabWidget::pane {
            border: 1px solid #2a3039;
            top: -1px;
            background: #10141a;
        }
        QTabBar::tab {
            background: #191f27;
            border: 1px solid #2a3039;
            color: #aeb9c7;
            padding: 9px 16px;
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
