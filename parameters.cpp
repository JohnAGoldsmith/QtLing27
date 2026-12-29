#include "parameters.h"

#include <QCoreApplication>
#include <QSettings>

const QList<Parameter>& all_parameters()
{
    static const QString step1 = QObject::tr("Find suffixes or prefixes (Ctrl+S, Ctrl+P)");
    static const QString step2 = QObject::tr("Good signatures inside bad (Ctrl+2, Ctrl+3)");
    static const QString step3 = QObject::tr("Repair low-entropy signatures (Ctrl+4)");
    static const QString step4 = QObject::tr("Split complex morphemes (Ctrl+5)");
    static const QString step8 = QObject::tr("Sublexicon (Ctrl+8)");

    static const QList<Parameter> parameters = {
        // key                      step   name                                                     default lowest highest decimals
        {"minimum_stem_length",     step1, QObject::tr("Minimum stem length"),                            2,   1,    20, 0},
        {"maximum_affix_length",    step1, QObject::tr("Maximum affix length"),                          10,   1,    50, 0},
        {"minimum_stem_count",      step1, QObject::tr("Minimum number of stems in a signature"),         2,   1,  1000, 0},
        {"minimum_robustness",      step2, QObject::tr("Ctrl+2: minimum robustness of a good signature"), 5,   0, 10000, 0},
        {"minimum_stem_length_fast",step2, QObject::tr("Ctrl+3: minimum length of a new stem"),           5,   1,    20, 0},
        {"minimum_stem_count_after",step2, QObject::tr("Minimum number of stems in a signature, from here on"), 1, 1, 1000, 0},
        {"entropy_to_enter",        step3, QObject::tr("Highest entropy at which a signature is tested"), 1.5, 0,    10, 2},
        {"longest_shift",           step3, QObject::tr("Most letters shifted from stem to affix"),        3,   1,    10, 0},
        {"minimum_words_to_split",  step4, QObject::tr("Minimum number of words that support a split"),   2,   1,  1000, 0},
        {"sublexicon_entropy",      step8, QObject::tr("Lowest entropy of a signature whose stems are kept"), 0.6, 0, 10, 2},
    };
    return parameters;
}

namespace {

const Parameter& find_parameter(const QString& key)
{
    for (const Parameter& parameter : all_parameters()) {
        if (parameter.key == key) { return parameter; }
    }
    qFatal("There is no parameter named %s", qPrintable(key));
}

} // namespace

double parameter_value(const QString& key)
{
    const Parameter& parameter = find_parameter(key);
    QSettings settings(QCoreApplication::organizationName(), QCoreApplication::applicationName());
    bool ok = false;
    const double value = settings.value("parameters/" + key).toDouble(&ok);
    if (!ok) { return parameter.default_value; }
    return qBound(parameter.lowest, value, parameter.highest);
}

void set_parameter_value(const QString& key, double value)
{
    QSettings settings(QCoreApplication::organizationName(), QCoreApplication::applicationName());
    if (value == find_parameter(key).default_value) { settings.remove("parameters/" + key); }
    else                                            { settings.setValue("parameters/" + key, value); }
}

QString describe_parameters(const QStringList& keys)
{
    QStringList descriptions;
    for (const QString& key : keys) {
        descriptions << find_parameter(key).name + " " + QString::number(parameter_value(key));
    }
    return descriptions.join("; ");
}
