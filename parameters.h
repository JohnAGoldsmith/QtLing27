#ifndef PARAMETERS_H
#define PARAMETERS_H

#include <QList>
#include <QString>
#include <QStringList>

// The numbers that govern the analysis. The user can change them in the Preferences window
// (preferences_dialog.cpp). A value that differs from the default is kept from one session to the next.
// Each step of the analysis reads its own parameters when it begins.

struct Parameter
{
    QString key;            // the name under which it is stored
    QString step;           // the step of the analysis that uses it
    QString name;           // what the user sees
    double  default_value;
    double  lowest;
    double  highest;
    int     decimals;       // 0 for a whole number
};

const QList<Parameter>& all_parameters();
double                  parameter_value(const QString& key);
void                    set_parameter_value(const QString& key, double value);

// For example "Minimum stem length 2; Maximum affix length 10"
QString                 describe_parameters(const QStringList& keys);

#endif // PARAMETERS_H
