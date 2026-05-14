#pragma once

#include <QApplication>

class StructureApp final : public QApplication {
public:
    StructureApp(int& argc, char** argv);

private:
    void applyDefaultStyle();
};
