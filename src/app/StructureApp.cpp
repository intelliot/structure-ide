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
    palette.setColor(QPalette::Window, QColor(11, 15, 20));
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
            background: #111820;
            border: 1px solid #25303b;
            border-radius: 6px;
        }
        QWidget#WorkspacePanel {
            background: #0f141a;
            border: 1px solid #25303b;
            border-radius: 6px;
        }
        QWidget#PanelHeader {
            background: #121923;
            border-bottom: 1px solid #25303b;
        }
        QLabel#PanelTitle {
            color: #f4f7fb;
            font-weight: 700;
            letter-spacing: 0.02em;
        }
        QLabel#PanelSubtitle {
            color: #8793a3;
            font-size: 12px;
            font-family: 'SF Mono', Menlo, monospace;
        }
        QLabel#AppTitle {
            color: #ffffff;
            font-weight: 800;
        }
        QComboBox, QPushButton, QToolButton, QLineEdit {
            background: #1b232d;
            border: 1px solid #344250;
            border-radius: 6px;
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
            background: #00c853;
            border-color: #00c853;
            color: #06120b;
            font-weight: 800;
            min-width: 124px;
        }
        QPushButton#PrimaryAction:hover {
            background: #20dd72;
            border-color: #20dd72;
        }
        QPushButton#PrimaryAction:pressed {
            background: #00ad49;
            border-color: #00ad49;
        }
        QPushButton#SecondaryAction {
            background: #18212b;
            border-color: #485867;
            color: #f1f5f9;
            font-weight: 700;
            min-width: 108px;
        }
        QPushButton#SecondaryAction:hover {
            background: #27313d;
            border-color: #758397;
        }
        QPushButton#HintAction {
            background: #18212b;
            border-color: #485867;
            color: #f1f5f9;
            font-weight: 700;
            min-width: 78px;
        }
        QPushButton#SendAction {
            background: #00c853;
            border-color: #00c853;
            color: #06120b;
            font-size: 18px;
            font-weight: 900;
            min-width: 42px;
            max-width: 42px;
            min-height: 38px;
            max-height: 38px;
            padding: 0;
        }
        QPushButton#SendAction:hover {
            background: #20dd72;
            border-color: #20dd72;
        }
        QPushButton#SendAction:pressed {
            background: #00ad49;
            border-color: #00ad49;
        }
        QPushButton#CompactAction {
            min-width: 64px;
        }
        QToolButton#SettingsAction {
            min-width: 84px;
        }
        QTabWidget::pane {
            border: 1px solid #25303b;
            top: -1px;
            background: #10141a;
        }
        QTabBar::tab {
            background: #141b24;
            border: 1px solid #25303b;
            color: #aeb9c7;
            padding: 9px 16px;
        }
        QTabBar::tab:selected {
            background: #1c2631;
            color: #ffffff;
            border-bottom-color: #1c2631;
        }
        QTabBar::tab:hover {
            background: #1a2330;
            color: #e8ecf1;
        }
        QSplitter::handle {
            background: #0b0f14;
        }
        QScrollBar:vertical {
            background: #0b0f14;
            border: 0;
            width: 10px;
            margin: 0;
        }
        QScrollBar::handle:vertical {
            background: #394656;
            border-radius: 5px;
            min-height: 28px;
        }
        QScrollBar::handle:vertical:hover {
            background: #516175;
        }
        QScrollBar::add-line:vertical, QScrollBar::sub-line:vertical,
        QScrollBar::add-page:vertical, QScrollBar::sub-page:vertical {
            height: 0;
            background: transparent;
            border: 0;
        }
        QScrollBar:horizontal {
            background: #0b0f14;
            border: 0;
            height: 10px;
            margin: 0;
        }
        QScrollBar::handle:horizontal {
            background: #394656;
            border-radius: 5px;
            min-width: 28px;
        }
        QScrollBar::handle:horizontal:hover {
            background: #516175;
        }
        QScrollBar::add-line:horizontal, QScrollBar::sub-line:horizontal,
        QScrollBar::add-page:horizontal, QScrollBar::sub-page:horizontal {
            width: 0;
            background: transparent;
            border: 0;
        }
    )CSS");
}
