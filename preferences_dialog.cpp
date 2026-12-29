// The Preferences window, after the one in the Linguistica of 2005.

#include "preferences_dialog.h"

#include <QCheckBox>
#include <QComboBox>
#include <QDialogButtonBox>
#include <QDoubleSpinBox>
#include <QGridLayout>
#include <QGroupBox>
#include <QLabel>
#include <QLineEdit>
#include <QPushButton>
#include <QTabWidget>
#include <QVBoxLayout>

#include "parameters.h"
#include "word_rules.h"

PreferencesDialog::PreferencesDialog(QWidget* parent) : QDialog(parent)
{
    setWindowTitle(tr("Preferences"));

    QTabWidget* tabs = new QTabWidget;
    tabs->addTab(create_word_rules_tab(), tr("Lexicon Preprocessing"));
    tabs->addTab(create_parameters_tab(), tr("Function Parameters"));

    QDialogButtonBox* buttons = new QDialogButtonBox(QDialogButtonBox::Ok | QDialogButtonBox::Cancel);
    connect(buttons, &QDialogButtonBox::accepted, this, &PreferencesDialog::accept);
    connect(buttons, &QDialogButtonBox::rejected, this, &PreferencesDialog::reject);

    QVBoxLayout* layout = new QVBoxLayout(this);
    layout->addWidget(tabs);
    layout->addWidget(buttons);
}

QWidget* PreferencesDialog::create_word_rules_tab()
{
    QWidget* tab = new QWidget;
    QVBoxLayout* layout = new QVBoxLayout(tab);
    QLabel* explanation = new QLabel(tr("These rules are applied to a file as it is read. "
                                        "Words that have already been read do not change. "
                                        "Words that become the same are merged, and their counts are added."));
    explanation->setWordWrap(true);
    layout->addWidget(explanation);

    QGroupBox* letters = new QGroupBox(tr("Letters and digits"));
    QGridLayout* letters_grid = new QGridLayout(letters);
    letters_grid->setColumnStretch(1, 1);
    m_lower_case = new QCheckBox(tr("Make &lower case"));
    letters_grid->addWidget(m_lower_case, 0, 0, 1, 2);
    m_digits = new QComboBox;
    m_digits->addItem(tr("Keep them"), int(DigitRule::Keep));
    m_digits->addItem(tr("Remove the digits (4th becomes th)"), int(DigitRule::RemoveDigits));
    m_digits->addItem(tr("Leave out every word that contains a digit"), int(DigitRule::RemoveWords));
    QLabel* digits_label = new QLabel(tr("&Digits:"));
    digits_label->setBuddy(m_digits);
    letters_grid->addWidget(digits_label, 1, 0);
    letters_grid->addWidget(m_digits, 1, 1);
    layout->addWidget(letters);

    QGroupBox* punctuation = new QGroupBox(tr("Remove these punctuation marks"));
    QGridLayout* punctuation_grid = new QGridLayout(punctuation);
    add_marks_row(punctuation_grid, tr("At the &beginning of a word:"), m_remove_preceding, m_preceding_marks);
    add_marks_row(punctuation_grid, tr("&Inside a word:"), m_remove_internal, m_internal_marks);
    add_marks_row(punctuation_grid, tr("At the &end of a word:"), m_remove_following, m_following_marks);
    layout->addWidget(punctuation);

    QPushButton* reset = new QPushButton(tr("Reset All to Defaults"));
    reset->setAutoDefault(false);
    connect(reset, &QPushButton::clicked, this, [this] { show_word_rules(WordRules()); });
    layout->addWidget(reset, 0, Qt::AlignLeft);
    layout->addStretch(1);

    show_word_rules(stored_word_rules());
    return tab;
}

// The list of marks can be edited only while its rule is checked.
void PreferencesDialog::add_marks_row(QGridLayout* grid, const QString& text, QCheckBox*& check_box, QLineEdit*& marks)
{
    check_box = new QCheckBox(text);
    marks = new QLineEdit;
    marks->setEnabled(false);
    connect(check_box, &QCheckBox::toggled, marks, &QLineEdit::setEnabled);
    const int row = grid->rowCount();
    grid->addWidget(check_box, row, 0);
    grid->addWidget(marks, row, 1);
}

void PreferencesDialog::show_word_rules(const WordRules& rules)
{
    m_lower_case->setChecked(rules.lower_case);
    m_digits->setCurrentIndex(m_digits->findData(int(rules.digits)));
    m_remove_preceding->setChecked(rules.remove_preceding);
    m_remove_internal->setChecked(rules.remove_internal);
    m_remove_following->setChecked(rules.remove_following);
    m_preceding_marks->setText(rules.preceding_marks);
    m_internal_marks->setText(rules.internal_marks);
    m_following_marks->setText(rules.following_marks);
}

QWidget* PreferencesDialog::create_parameters_tab()
{
    QWidget* tab = new QWidget;
    QVBoxLayout* layout = new QVBoxLayout(tab);
    layout->addWidget(new QLabel(tr("A new value is used the next time you run the step.")));

    // one box for each step of the analysis
    QString step;
    QGridLayout* grid = nullptr;
    for (const Parameter& parameter : all_parameters()) {
        if (parameter.step != step) {
            step = parameter.step;
            QGroupBox* group = new QGroupBox(step);
            grid = new QGridLayout(group);
            grid->setColumnStretch(0, 1);
            layout->addWidget(group);
        }
        QDoubleSpinBox* box = new QDoubleSpinBox;
        box->setDecimals(parameter.decimals);
        box->setSingleStep(parameter.decimals == 0 ? 1 : 0.1);
        box->setRange(parameter.lowest, parameter.highest);
        box->setValue(parameter_value(parameter.key));
        m_parameter_boxes[parameter.key] = box;

        QLabel* name = new QLabel(parameter.name);
        name->setBuddy(box);
        const int row = grid->rowCount();
        grid->addWidget(name, row, 0);
        grid->addWidget(box, row, 1);
        grid->addWidget(new QLabel(tr("(default %1)").arg(parameter.default_value)), row, 2);
    }

    QPushButton* reset = new QPushButton(tr("Reset All to Defaults"));
    reset->setAutoDefault(false);
    connect(reset, &QPushButton::clicked, this, &PreferencesDialog::reset_parameters);
    layout->addWidget(reset, 0, Qt::AlignLeft);
    layout->addStretch(1);
    return tab;
}

void PreferencesDialog::reset_parameters()
{
    for (const Parameter& parameter : all_parameters()) {
        m_parameter_boxes[parameter.key]->setValue(parameter.default_value);
    }
}

void PreferencesDialog::accept()
{
    WordRules rules;
    rules.lower_case        = m_lower_case->isChecked();
    rules.digits            = DigitRule(m_digits->currentData().toInt());
    rules.remove_preceding  = m_remove_preceding->isChecked();
    rules.remove_internal   = m_remove_internal->isChecked();
    rules.remove_following  = m_remove_following->isChecked();
    rules.preceding_marks   = m_preceding_marks->text();
    rules.internal_marks    = m_internal_marks->text();
    rules.following_marks   = m_following_marks->text();
    store_word_rules(rules);

    for (const Parameter& parameter : all_parameters()) {
        set_parameter_value(parameter.key, m_parameter_boxes[parameter.key]->value());
    }
    QDialog::accept();
}
