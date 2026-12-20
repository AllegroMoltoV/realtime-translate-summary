#include "settings-dialog.h"

#include "api-key-store.h"
#include "controller.h"
#include "core/keywords.h"
#include "core/start-check.h"
#include "core/summary-parser.h"
#include "plugin-settings.h"

#include <obs-module.h>

#include <QCheckBox>
#include <QDialogButtonBox>
#include <QDoubleSpinBox>
#include <QFormLayout>
#include <QGroupBox>
#include <QHBoxLayout>
#include <QLabel>
#include <QComboBox>
#include <QScrollArea>
#include <QLineEdit>
#include <QPlainTextEdit>
#include <QPushButton>
#include <QSpinBox>
#include <QVBoxLayout>

namespace rts {

namespace {

QString text(const char *key)
{
	return QString::fromUtf8(obs_module_text(key));
}

QLabel *error_label(QWidget *parent)
{
	auto *label = new QLabel(parent);
	label->setStyleSheet("color: #d9534f;");
	label->setWordWrap(true);
	label->hide();
	return label;
}

} // namespace

SettingsDialog::SettingsDialog(QWidget *parent) : QDialog(parent)
{
	setWindowTitle(text("Settings.Title"));
	setAttribute(Qt::WA_DeleteOnClose);

	// API キー
	auto *key_group = new QGroupBox(text("Settings.ApiKey"), this);
	status_label_ = new QLabel(key_group);
	key_edit_ = new QLineEdit(key_group);
	// 入力は伏せ字にし、保存済みのキーは表示しない
	key_edit_->setEchoMode(QLineEdit::Password);
	key_edit_->setMinimumWidth(320);
	save_button_ = new QPushButton(text("Settings.ApiKey.Save"), key_group);
	delete_button_ = new QPushButton(text("Settings.ApiKey.Delete"), key_group);
	auto *input_row = new QHBoxLayout();
	input_row->addWidget(key_edit_, 1);
	input_row->addWidget(save_button_);
	input_row->addWidget(delete_button_);
	key_message_label_ = error_label(key_group);
	auto *issue_label = new QLabel(text("Settings.ApiKey.Issue"), key_group);
	issue_label->setTextFormat(Qt::RichText);
	issue_label->setOpenExternalLinks(true);
	// プラグインは無料で、OpenAI API の利用料金は利用者の負担であることを示す
	auto *cost_label = new QLabel(text("Settings.ApiKey.Cost"), key_group);
	cost_label->setWordWrap(true);
	auto *key_layout = new QVBoxLayout(key_group);
	key_layout->addWidget(status_label_);
	key_layout->addLayout(input_row);
	key_layout->addWidget(key_message_label_);
	key_layout->addWidget(issue_label);
	key_layout->addWidget(cost_label);

	// 固有名詞のヒントと概要の値
	const GlobalSettings global = PluginSettings::instance().global();
	auto *options_group = new QGroupBox(text("Settings.Options"), this);
	keywords_edit_ = new QPlainTextEdit(options_group);
	keywords_edit_->setPlainText(QString::fromStdString(global.keywords_text));
	keywords_edit_->setMinimumHeight(90);
	keywords_message_label_ = error_label(options_group);
	summary_limits_ = global.summary_limits;
	auto *max_chars = new QSpinBox(options_group);
	max_chars->setRange(kMinSummaryMaxChars, kMaxSummaryMaxChars);
	max_chars->setValue(summary_limits_.for_language(global.languages.summary));
	interval_spin_ = new QDoubleSpinBox(options_group);
	interval_spin_->setRange(0.5, 3600.0);
	interval_spin_->setDecimals(1);
	interval_spin_->setSuffix(text("Settings.Seconds"));
	interval_spin_->setValue(global.summary_interval_seconds);
	auto *options_layout = new QFormLayout(options_group);
	const auto language_combo = [options_group](Language selected) {
		auto *combo = new QComboBox(options_group);
		combo->addItem(text("Language.Japanese"), static_cast<int>(Language::Japanese));
		combo->addItem(text("Language.English"), static_cast<int>(Language::English));
		combo->setCurrentIndex(combo->findData(static_cast<int>(selected)));
		return combo;
	};
	speech_combo_ = language_combo(global.languages.speech);
	summary_combo_ = language_combo(global.languages.summary);
	const auto summary_language = [this] {
		return static_cast<Language>(summary_combo_->currentData().toInt());
	};
	connect(max_chars, &QSpinBox::valueChanged, this,
		[this, summary_language](int value) { summary_limits_.set(summary_language(), value); });
	connect(summary_combo_, &QComboBox::currentIndexChanged, this, [this, summary_language, max_chars] {
		max_chars->setValue(summary_limits_.for_language(summary_language()));
	});
	auto *translation = new QLabel(options_group);
	const auto update_translation = [this, translation] {
		Languages languages;
		languages.speech = static_cast<Language>(speech_combo_->currentData().toInt());
		const auto index = speech_combo_->findData(static_cast<int>(languages.translation()));
		translation->setText(speech_combo_->itemText(index));
	};
	connect(speech_combo_, &QComboBox::currentIndexChanged, this, update_translation);
	update_translation();
	options_layout->addRow(text("Settings.Speech"), speech_combo_);
	options_layout->addRow(text("Settings.TranslateTo"), translation);
	options_layout->addRow(text("Settings.SummaryLanguage"), summary_combo_);
	options_layout->addRow(text("Settings.Keywords"), keywords_edit_);
	auto *keywords_help = new QLabel(text("Settings.Keywords.Help"), options_group);
	keywords_help->setWordWrap(true);
	options_layout->addRow(QString(), keywords_help);
	options_layout->addRow(QString(), keywords_message_label_);
	options_layout->addRow(text("Settings.MaxChars"), max_chars);
	options_layout->addRow(text("Settings.Interval"), interval_spin_);
	placeholders_check_ = new QCheckBox(text("Settings.Placeholders"), options_group);
	placeholders_check_->setChecked(global.show_placeholders);
	options_layout->addRow(placeholders_check_);

	// 停止し忘れによる課金を防ぐための自動停止
	auto_stop_check_ = new QCheckBox(text("Settings.AutoStop"), options_group);
	auto_stop_check_->setChecked(global.auto_stop_enabled);
	auto_stop_spin_ = new QSpinBox(options_group);
	auto_stop_spin_->setRange(kMinAutoStopMinutes, kMaxAutoStopMinutes);
	auto_stop_spin_->setSuffix(text("Settings.Minutes"));
	auto_stop_spin_->setValue(global.auto_stop_minutes);
	auto_stop_spin_->setEnabled(global.auto_stop_enabled);
	connect(auto_stop_check_, &QCheckBox::toggled, auto_stop_spin_, &QSpinBox::setEnabled);
	auto *auto_stop_row = new QHBoxLayout();
	auto_stop_row->addWidget(auto_stop_check_);
	auto_stop_row->addWidget(auto_stop_spin_);
	auto_stop_row->addStretch(1);
	options_layout->addRow(auto_stop_row);
	auto *applies_next = new QLabel(text("Settings.AppliesNext"), options_group);
	applies_next->setWordWrap(true);
	options_layout->addRow(applies_next);

	auto *buttons = new QDialogButtonBox(QDialogButtonBox::Ok | QDialogButtonBox::Cancel, this);
	connect(buttons, &QDialogButtonBox::accepted, this, [this] { on_accept(); });
	connect(buttons, &QDialogButtonBox::rejected, this, &QDialog::reject);

	auto *layout = new QVBoxLayout(this);
	layout->addWidget(key_group);
	auto *scroll = new QScrollArea(this);
	scroll->setWidgetResizable(true);
	scroll->setWidget(options_group);
	scroll->setMinimumHeight(180);
	layout->addWidget(scroll, 1);
	resize(620, 760);
	layout->addWidget(buttons);

	connect(save_button_, &QPushButton::clicked, this, [this] { on_save_key(); });
	connect(delete_button_, &QPushButton::clicked, this, [this] { on_delete_key(); });
	connect(key_edit_, &QLineEdit::returnPressed, this, [this] { on_save_key(); });

	refresh_status();
}

void SettingsDialog::refresh_status()
{
	if (!api_key_storage_supported()) {
		status_label_->setText(text("Settings.ApiKey.Unsupported"));
		key_edit_->setEnabled(false);
		save_button_->setEnabled(false);
		delete_button_->setEnabled(false);
		return;
	}

	std::string key;
	const ApiKeyStatus status = load_saved_api_key(key);
	if (status == ApiKeyStatus::Ok)
		status_label_->setText(text("Settings.ApiKey.Saved"));
	else if (status == ApiKeyStatus::DecryptFailed)
		status_label_->setText(text("Settings.ApiKey.DecryptFailed"));
	else
		status_label_->setText(text("Settings.ApiKey.NotSaved"));
	delete_button_->setEnabled(status == ApiKeyStatus::Ok || status == ApiKeyStatus::DecryptFailed);
}

void SettingsDialog::on_save_key()
{
	const ApiKeyStatus status = save_api_key(key_edit_->text().toStdString());
	if (status == ApiKeyStatus::InvalidKey) {
		show_key_error("Settings.ApiKey.Invalid");
		return;
	}
	if (status != ApiKeyStatus::Ok) {
		show_key_error("Settings.ApiKey.SaveFailed");
		return;
	}
	key_edit_->clear();
	key_message_label_->hide();
	refresh_status();
}

void SettingsDialog::on_delete_key()
{
	const ApiKeyStatus status = delete_saved_api_key();
	if (status != ApiKeyStatus::Ok && status != ApiKeyStatus::NotFound) {
		show_key_error("Settings.ApiKey.DeleteFailed");
		return;
	}
	key_message_label_->hide();
	refresh_status();
}

void SettingsDialog::on_accept()
{
	const std::string keywords = keywords_edit_->toPlainText().toStdString();
	const KeywordParseResult parsed = parse_keywords(keywords);
	if (!parsed.ok()) {
		QStringList lines;
		for (const int line : parsed.invalid_lines)
			lines << QString::number(line);
		keywords_message_label_->setText(text("Settings.Keywords.Invalid").arg(lines.join(", ")));
		keywords_message_label_->show();
		return;
	}

	GlobalSettings settings;
	settings.languages.speech = static_cast<Language>(speech_combo_->currentData().toInt());
	settings.languages.summary = static_cast<Language>(summary_combo_->currentData().toInt());
	settings.keywords_text = keywords;
	settings.summary_limits = summary_limits_;
	settings.summary_interval_seconds = interval_spin_->value();
	settings.show_placeholders = placeholders_check_->isChecked();
	settings.auto_stop_enabled = auto_stop_check_->isChecked();
	settings.auto_stop_minutes = auto_stop_spin_->value();
	PluginSettings::instance().set_global(settings);
	// 仮の文字列の表示の切り替えを、停止中ならすぐ表示先に反映する
	Controller::instance().show_idle_on_selected_targets();
	accept();
}

void SettingsDialog::show_key_error(const char *text_key)
{
	key_message_label_->setText(text(text_key));
	key_message_label_->show();
}

} // namespace rts
