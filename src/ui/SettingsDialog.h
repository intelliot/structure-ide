#pragma once

#include "storage/Database.h"

#include <QComboBox>
#include <QCheckBox>
#include <QDialog>
#include <QDoubleSpinBox>
#include <QLineEdit>
#include <QSpinBox>

class SettingsDialog final : public QDialog {
    Q_OBJECT

public:
    explicit SettingsDialog(Database& database, QWidget* parent = nullptr);

signals:
    void settingsSaved();

private:
    void load();
    void save();

    Database& database_;
    QLineEdit* endpoint_ = nullptr;
    QLineEdit* model_ = nullptr;
    QDoubleSpinBox* llmTemperature_ = nullptr;
    QSpinBox* llmMaxTokens_ = nullptr;
    QSpinBox* llmTimeoutSeconds_ = nullptr;
    QLineEdit* llmKeepAlive_ = nullptr;
    QCheckBox* warmupOnStart_ = nullptr;
    QLineEdit* compiler_ = nullptr;
    QLineEdit* python_ = nullptr;
    QComboBox* cppStandard_ = nullptr;
    QComboBox* defaultMode_ = nullptr;
    QComboBox* defaultLanguage_ = nullptr;
    QSpinBox* maxHint_ = nullptr;
    QComboBox* theme_ = nullptr;
};
