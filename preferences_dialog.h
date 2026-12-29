#ifndef PREFERENCES_DIALOG_H
#define PREFERENCES_DIALOG_H

#include <QDialog>
#include <QMap>
#include <QString>

class QCheckBox;
class QComboBox;
class QDoubleSpinBox;
class QGridLayout;
class QLineEdit;
class QTableWidget;
struct WordRules;

// The Preferences window. Nothing is stored unless the user presses OK.
class PreferencesDialog : public QDialog
{
    Q_OBJECT
    QMap<QString, QDoubleSpinBox*> m_parameter_boxes;   // by the key of the parameter

    QComboBox*  m_line_final_dash;
    QTableWidget* m_replacements;       // two columns: find, replace with
    QCheckBox*  m_lower_case;
    QComboBox*  m_digits;
    QCheckBox*  m_remove_preceding;
    QCheckBox*  m_remove_internal;
    QCheckBox*  m_remove_following;
    QLineEdit*  m_preceding_marks;
    QLineEdit*  m_internal_marks;
    QLineEdit*  m_following_marks;

    QWidget*    create_word_rules_tab();
    QWidget*    create_replacements_box();
    void        add_replacement(const QString& find, const QString& replace_with);
    void        remove_replacement();
    void        move_replacement(int distance);
    void        add_marks_row(QGridLayout* grid, const QString& text, QCheckBox*& check_box, QLineEdit*& marks);
    void        show_word_rules(const WordRules& rules);
    QWidget*    create_parameters_tab();
    void        reset_parameters();

public:
    explicit PreferencesDialog(QWidget* parent);
    void        accept() override;
};

#endif // PREFERENCES_DIALOG_H
