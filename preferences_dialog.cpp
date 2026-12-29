// The Preferences window, after the one in the Linguistica of 2005.

#include "preferences_dialog.h"

#include <QDialogButtonBox>
#include <QDoubleSpinBox>
#include <QGridLayout>
#include <QGroupBox>
#include <QLabel>
#include <QPushButton>
#include <QTabWidget>
#include <QVBoxLayout>

#include "parameters.h"

PreferencesDialog::PreferencesDialog(QWidget* parent) : QDialog(parent)
{
    setWindowTitle(tr("Preferences"));

    QTabWidget* tabs = new QTabWidget;
    tabs->addTab(create_parameters_tab(), tr("Function Parameters"));

    QDialogButtonBox* buttons = new QDialogButtonBox(QDialogButtonBox::Ok | QDialogButtonBox::Cancel);
    connect(buttons, &QDialogButtonBox::accepted, this, &PreferencesDialog::accept);
    connect(buttons, &QDialogButtonBox::rejected, this, &PreferencesDialog::reject);

    QVBoxLayout* layout = new QVBoxLayout(this);
    layout->addWidget(tabs);
    layout->addWidget(buttons);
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
    for (const Parameter& parameter : all_parameters()) {
        set_parameter_value(parameter.key, m_parameter_boxes[parameter.key]->value());
    }
    QDialog::accept();
}
