#ifndef PREFERENCES_DIALOG_H
#define PREFERENCES_DIALOG_H

#include <QDialog>
#include <QMap>
#include <QString>

class QDoubleSpinBox;

// The Preferences window. Nothing is stored unless the user presses OK.
class PreferencesDialog : public QDialog
{
    Q_OBJECT
    QMap<QString, QDoubleSpinBox*> m_parameter_boxes;   // by the key of the parameter

    QWidget*    create_parameters_tab();
    void        reset_parameters();

public:
    explicit PreferencesDialog(QWidget* parent);
    void        accept() override;
};

#endif // PREFERENCES_DIALOG_H
