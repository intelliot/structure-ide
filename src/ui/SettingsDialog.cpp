#include "ui/SettingsDialog.h"

#include <QDialogButtonBox>
#include <QFormLayout>
#include <QLabel>
#include <QVBoxLayout>

SettingsDialog::SettingsDialog(Database& database, QWidget* parent)
    : QDialog(parent)
    , database_(database)
{
    setWindowTitle("Structure Settings");
    resize(620, 560);

    auto* layout = new QVBoxLayout(this);
    auto* form = new QFormLayout();

    endpoint_ = new QLineEdit(this);
    model_ = new QLineEdit(this);
    llmTemperature_ = new QDoubleSpinBox(this);
    llmTemperature_->setRange(0.0, 2.0);
    llmTemperature_->setSingleStep(0.1);
    llmTemperature_->setDecimals(1);
    llmMaxTokens_ = new QSpinBox(this);
    llmMaxTokens_->setRange(64, 4096);
    llmMaxTokens_->setSingleStep(64);
    llmTimeoutSeconds_ = new QSpinBox(this);
    llmTimeoutSeconds_->setRange(10, 300);
    llmTimeoutSeconds_->setSuffix(" sec");
    llmKeepAlive_ = new QLineEdit(this);
    warmupOnStart_ = new QCheckBox("Warm local model when Structure opens", this);
    compiler_ = new QLineEdit(this);
    python_ = new QLineEdit(this);

    cppStandard_ = new QComboBox(this);
    cppStandard_->addItems({"c++17", "c++20"});

    defaultMode_ = new QComboBox(this);
    defaultMode_->addItems({"Learn", "Interview", "Debug", "Speedrun", "Review"});

    defaultLanguage_ = new QComboBox(this);
    defaultLanguage_->addItems({"C++", "Python"});

    maxHint_ = new QSpinBox(this);
    maxHint_->setRange(0, 6);

    theme_ = new QComboBox(this);
    theme_->addItems({"dark", "light", "system"});

    form->addRow("LLM endpoint", endpoint_);
    form->addRow("Model", model_);
    form->addRow("Temperature", llmTemperature_);
    form->addRow("Max tokens", llmMaxTokens_);
    form->addRow("LLM timeout", llmTimeoutSeconds_);
    form->addRow("Keep alive", llmKeepAlive_);
    form->addRow("Warmup", warmupOnStart_);
    form->addRow("C++ standard", cppStandard_);
    form->addRow("Compiler", compiler_);
    form->addRow("Python", python_);
    form->addRow("Default mode", defaultMode_);
    form->addRow("Default language", defaultLanguage_);
    form->addRow("Max hint level", maxHint_);
    form->addRow("Theme", theme_);
    layout->addLayout(form);

    auto* privacy = new QLabel("Structure is local-first. Your code, attempts, review cards, and interview practice history are stored locally on your machine. The app is designed to work with local LLMs and does not require cloud inference.");
    privacy->setWordWrap(true);
    privacy->setStyleSheet("color: #aeb7c2;");
    layout->addWidget(privacy);

    auto* buttons = new QDialogButtonBox(QDialogButtonBox::Save | QDialogButtonBox::Cancel, this);
    layout->addWidget(buttons);

    connect(buttons, &QDialogButtonBox::accepted, this, [this] {
        save();
        emit settingsSaved();
        accept();
    });
    connect(buttons, &QDialogButtonBox::rejected, this, &QDialog::reject);

    load();
}

void SettingsDialog::load()
{
    endpoint_->setText(database_.setting("llm_endpoint", "http://127.0.0.1:11434/v1/chat/completions"));
    model_->setText(database_.setting("llm_model", "gemma4:e4b"));
    llmTemperature_->setValue(database_.setting("llm_temperature", "0.4").toDouble());
    llmMaxTokens_->setValue(database_.setting("llm_max_tokens", "512").toInt());
    llmTimeoutSeconds_->setValue(database_.setting("llm_timeout_ms", "120000").toInt() / 1000);
    llmKeepAlive_->setText(database_.setting("llm_keep_alive", "1h"));
    warmupOnStart_->setChecked(database_.setting("llm_warmup_on_start", "true") == "true");
    compiler_->setText(database_.setting("compiler_path", "clang++"));
    python_->setText(database_.setting("python_path", "python3"));
    cppStandard_->setCurrentText(database_.setting("cpp_standard", "c++17"));
    defaultMode_->setCurrentText(database_.setting("default_mode", "Interview"));
    defaultLanguage_->setCurrentText(database_.setting("default_language", "C++"));
    maxHint_->setValue(database_.setting("max_hint_level", "6").toInt());
    theme_->setCurrentText(database_.setting("theme", "dark"));
}

void SettingsDialog::save()
{
    database_.setSetting("llm_endpoint", endpoint_->text().trimmed());
    database_.setSetting("llm_model", model_->text().trimmed());
    database_.setSetting("llm_temperature", QString::number(llmTemperature_->value(), 'f', 1));
    database_.setSetting("llm_max_tokens", QString::number(llmMaxTokens_->value()));
    database_.setSetting("llm_timeout_ms", QString::number(llmTimeoutSeconds_->value() * 1000));
    database_.setSetting("llm_keep_alive", llmKeepAlive_->text().trimmed().isEmpty() ? QStringLiteral("1h") : llmKeepAlive_->text().trimmed());
    database_.setSetting("llm_warmup_on_start", warmupOnStart_->isChecked() ? QStringLiteral("true") : QStringLiteral("false"));
    database_.setSetting("compiler_path", compiler_->text().trimmed());
    database_.setSetting("python_path", python_->text().trimmed());
    database_.setSetting("cpp_standard", cppStandard_->currentText());
    database_.setSetting("default_mode", defaultMode_->currentText());
    database_.setSetting("default_language", defaultLanguage_->currentText());
    database_.setSetting("max_hint_level", QString::number(maxHint_->value()));
    database_.setSetting("theme", theme_->currentText());
}
