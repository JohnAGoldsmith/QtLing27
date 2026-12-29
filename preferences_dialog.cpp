// The Preferences window, after the one in the Linguistica of 2005.

#include "preferences_dialog.h"

#include <QCheckBox>
#include <QComboBox>
#include <QDialogButtonBox>
#include <QDoubleSpinBox>
#include <QGridLayout>
#include <QGroupBox>
#include <QHeaderView>
#include <QLabel>
#include <QLineEdit>
#include <QMessageBox>
#include <QPushButton>
#include <QTableWidget>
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
    resize(620, qMax(700, sizeHint().height()));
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

    QGroupBox* lines = new QGroupBox(tr("Dash at the end of a line (plain text files only)"));
    QVBoxLayout* lines_layout = new QVBoxLayout(lines);
    m_line_final_dash = new QComboBox;
    m_line_final_dash->addItem(tr("Leave the two parts separate"), int(DashRule::Keep));
    m_line_final_dash->addItem(tr("Join the word, remove the dash"), int(DashRule::JoinWithoutDash));
    m_line_final_dash->addItem(tr("Join the word, leave the dash"), int(DashRule::JoinWithDash));
    lines_layout->addWidget(m_line_final_dash);
    layout->addWidget(lines);

    layout->addWidget(create_replacements_box(), 1);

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

    show_word_rules(stored_word_rules());
    return tab;
}

QWidget* PreferencesDialog::create_replacements_box()
{
    QGroupBox* box = new QGroupBox(tr("Replacements"));
    QGridLayout* grid = new QGridLayout(box);
    QLabel* explanation = new QLabel(tr("Made in this order, before the rules below. "
                                        "\"Find\" is a regular expression. In \"Replace with\", \\1 stands for what "
                                        "the first pair of parentheses matched. A space divides the word in two."));
    explanation->setWordWrap(true);
    grid->addWidget(explanation, 0, 0, 1, 2);

    m_replacements = new QTableWidget(0, 2);
    m_replacements->setHorizontalHeaderLabels({tr("Find"), tr("Replace with")});
    m_replacements->horizontalHeader()->setSectionResizeMode(QHeaderView::Stretch);
    m_replacements->setSelectionMode(QAbstractItemView::SingleSelection);
    m_replacements->setMinimumHeight(110);
    grid->addWidget(m_replacements, 1, 0);

    QVBoxLayout* buttons = new QVBoxLayout;
    const auto add_button = [&](const QString& text, auto action) {
        QPushButton* button = new QPushButton(text);
        button->setAutoDefault(false);
        connect(button, &QPushButton::clicked, this, action);
        buttons->addWidget(button);
    };
    add_button(tr("&Add"), [this] {
        add_replacement(QString(), QString());
        m_replacements->setFocus();
        m_replacements->setCurrentCell(m_replacements->rowCount() - 1, 0);
        m_replacements->editItem(m_replacements->currentItem());
    });
    add_button(tr("&Remove"),    [this] { remove_replacement(); });
    add_button(tr("Move &Up"),   [this] { move_replacement(-1); });
    add_button(tr("Move Do&wn"), [this] { move_replacement(1); });
    buttons->addStretch(1);
    grid->addLayout(buttons, 1, 1);
    return box;
}

void PreferencesDialog::add_replacement(const QString& find, const QString& replace_with)
{
    const int row = m_replacements->rowCount();
    m_replacements->insertRow(row);
    m_replacements->setItem(row, 0, new QTableWidgetItem(find));
    m_replacements->setItem(row, 1, new QTableWidgetItem(replace_with));
}

void PreferencesDialog::remove_replacement()
{
    if (m_replacements->currentRow() >= 0) { m_replacements->removeRow(m_replacements->currentRow()); }
}

void PreferencesDialog::move_replacement(int distance)
{
    const int from = m_replacements->currentRow();
    const int to = from + distance;
    if (from < 0 || to < 0 || to >= m_replacements->rowCount()) { return; }
    const int column = m_replacements->currentColumn();
    for (int n = 0; n < m_replacements->columnCount(); n++) {
        QTableWidgetItem* moved = m_replacements->takeItem(from, n);
        m_replacements->setItem(from, n, m_replacements->takeItem(to, n));
        m_replacements->setItem(to, n, moved);
    }
    m_replacements->setCurrentCell(to, column);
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
    m_line_final_dash->setCurrentIndex(m_line_final_dash->findData(int(rules.line_final_dash)));
    m_replacements->setRowCount(0);
    for (const Replacement& replacement : rules.replacements) {
        add_replacement(replacement.find, replacement.replace_with);
    }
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
    rules.line_final_dash = DashRule(m_line_final_dash->currentData().toInt());
    for (int row = 0; row < m_replacements->rowCount(); row++) {
        const Replacement replacement{m_replacements->item(row, 0)->text(), m_replacements->item(row, 1)->text()};
        if (replacement.find.isEmpty()) { continue; }
        const QRegularExpression expression = replacement.expression();
        if (!expression.isValid()) {
            // the window stays open, so that the user can correct it
            QMessageBox::warning(this, tr("Preferences"), tr("\"%1\" is not a valid regular expression:\n%2.")
                                                              .arg(replacement.find, expression.errorString()));
            m_replacements->setCurrentCell(row, 0);
            return;
        }
        rules.replacements << replacement;
    }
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
