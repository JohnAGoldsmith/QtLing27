#include "word_rules.h"

#include <QCoreApplication>
#include <QObject>
#include <QSettings>
#include <algorithm>

QRegularExpression Replacement::expression() const
{
    // with this option, \w, \d and \b treat accented and non-Roman letters as letters
    return QRegularExpression(find, QRegularExpression::UseUnicodePropertiesOption);
}

bool WordRules::divides_word(const QString& last_word) const
{
    return line_final_dash != DashRule::Keep
        && last_word.size() > 1 && last_word.endsWith('-') && !last_word.endsWith("--");
}

QString WordRules::join_divided_word(const QString& first_half, const QString& second_half) const
{
    return (line_final_dash == DashRule::JoinWithoutDash ? first_half.chopped(1) : first_half) + second_half;
}

bool WordRules::is_active() const
{
    return line_final_dash != DashRule::Keep || !replacements.isEmpty() || lower_case || digits != DigitRule::Keep
        || (remove_preceding && !preceding_marks.isEmpty())
        || (remove_internal && !internal_marks.isEmpty())
        || (remove_following && !following_marks.isEmpty());
}

QString WordRules::describe() const
{
    if (!is_active()) { return QObject::tr("none"); }
    QStringList rules;
    if (line_final_dash == DashRule::JoinWithoutDash)   { rules << QObject::tr("join words divided at the end of a line, without the dash"); }
    if (line_final_dash == DashRule::JoinWithDash)      { rules << QObject::tr("join words divided at the end of a line, with the dash"); }
    for (const Replacement& replacement : replacements) {
        rules << QObject::tr("replace \"%1\" with \"%2\"").arg(replacement.find, replacement.replace_with);
    }
    if (lower_case)                         { rules << QObject::tr("make lower case"); }
    if (digits == DigitRule::RemoveDigits)  { rules << QObject::tr("remove digits"); }
    if (digits == DigitRule::RemoveWords)   { rules << QObject::tr("leave out words that contain a digit"); }
    if (remove_preceding && !preceding_marks.isEmpty()) {
        rules << QObject::tr("remove at the beginning of a word: %1").arg(preceding_marks);
    }
    if (remove_internal && !internal_marks.isEmpty()) {
        rules << QObject::tr("remove inside a word: %1").arg(internal_marks);
    }
    if (remove_following && !following_marks.isEmpty()) {
        rules << QObject::tr("remove at the end of a word: %1").arg(following_marks);
    }
    return rules.join("; ");
}

QStringList WordRules::apply(const QString& word) const
{
    QString text = word;
    for (const Replacement& replacement : replacements) {
        text.replace(replacement.expression(), replacement.replace_with);
    }
    QStringList words;
    const QStringList pieces = text.simplified().split(' ', Qt::SkipEmptyParts);
    for (const QString& piece : pieces) {
        const QString cleaned = clean(piece);
        if (!cleaned.isEmpty()) { words << cleaned; }
    }
    return words;
}

QString WordRules::clean(QString word) const
{
    const auto is_digit = [](QChar c) { return c.isDigit(); };
    if (digits == DigitRule::RemoveWords && std::any_of(word.cbegin(), word.cend(), is_digit)) { return QString(); }
    if (digits == DigitRule::RemoveDigits)  { word.removeIf(is_digit); }
    if (lower_case)                         { word = word.toLower(); }

    if (remove_preceding) {
        qsizetype n = 0;
        while (n < word.size() && preceding_marks.contains(word[n])) { n++; }
        word.remove(0, n);
    }
    if (remove_following) {
        while (!word.isEmpty() && following_marks.contains(word.back())) { word.chop(1); }
    }
    if (remove_internal) {
        // The marks at the two ends of the word are not inside it: they stay.
        qsizetype first = 0;
        qsizetype last = word.size() - 1;
        while (first < word.size() && internal_marks.contains(word[first])) { first++; }
        while (last > first && internal_marks.contains(word[last]))         { last--; }
        for (qsizetype n = last - 1; n > first; n--) {
            if (internal_marks.contains(word[n])) { word.remove(n, 1); }
        }
    }
    return word;
}

QMap<QString, int> WordRules::apply(const QMap<QString, int>& word_counts) const
{
    if (!is_active()) { return word_counts; }
    QMap<QString, int> new_counts;
    for (auto iter = word_counts.cbegin(); iter != word_counts.cend(); ++iter) {
        const QStringList words = apply(iter.key());
        for (const QString& word : words) { new_counts[word] += iter.value(); }
    }
    return new_counts;
}

WordRules stored_word_rules()
{
    QSettings settings(QCoreApplication::organizationName(), QCoreApplication::applicationName());
    WordRules rules;    // begins with the defaults
    const QString dash = settings.value("word_rules/line_final_dash").toString();
    if (dash == "join_without_dash")    { rules.line_final_dash = DashRule::JoinWithoutDash; }
    if (dash == "join_with_dash")       { rules.line_final_dash = DashRule::JoinWithDash; }
    const int count = settings.beginReadArray("word_rules/replacements");
    for (int n = 0; n < count; n++) {
        settings.setArrayIndex(n);
        const Replacement replacement{settings.value("find").toString(), settings.value("replace_with").toString()};
        if (!replacement.find.isEmpty() && replacement.expression().isValid()) { rules.replacements << replacement; }
    }
    settings.endArray();
    rules.lower_case        = settings.value("word_rules/lower_case", rules.lower_case).toBool();
    const QString digits    = settings.value("word_rules/digits").toString();
    if (digits == "remove_digits")  { rules.digits = DigitRule::RemoveDigits; }
    if (digits == "remove_words")   { rules.digits = DigitRule::RemoveWords; }
    rules.remove_preceding  = settings.value("word_rules/remove_preceding", rules.remove_preceding).toBool();
    rules.remove_internal   = settings.value("word_rules/remove_internal", rules.remove_internal).toBool();
    rules.remove_following  = settings.value("word_rules/remove_following", rules.remove_following).toBool();
    rules.preceding_marks   = settings.value("word_rules/preceding_marks", rules.preceding_marks).toString();
    rules.internal_marks    = settings.value("word_rules/internal_marks", rules.internal_marks).toString();
    rules.following_marks   = settings.value("word_rules/following_marks", rules.following_marks).toString();
    return rules;
}

void store_word_rules(const WordRules& rules)
{
    QSettings settings(QCoreApplication::organizationName(), QCoreApplication::applicationName());
    settings.setValue("word_rules/line_final_dash", rules.line_final_dash == DashRule::JoinWithoutDash ? "join_without_dash"
                                                  : rules.line_final_dash == DashRule::JoinWithDash    ? "join_with_dash" : "keep");
    settings.remove("word_rules/replacements");
    settings.beginWriteArray("word_rules/replacements", rules.replacements.size());
    for (int n = 0; n < rules.replacements.size(); n++) {
        settings.setArrayIndex(n);
        settings.setValue("find", rules.replacements[n].find);
        settings.setValue("replace_with", rules.replacements[n].replace_with);
    }
    settings.endArray();
    settings.setValue("word_rules/lower_case", rules.lower_case);
    settings.setValue("word_rules/digits", rules.digits == DigitRule::RemoveDigits ? "remove_digits"
                                         : rules.digits == DigitRule::RemoveWords  ? "remove_words" : "keep");
    settings.setValue("word_rules/remove_preceding", rules.remove_preceding);
    settings.setValue("word_rules/remove_internal", rules.remove_internal);
    settings.setValue("word_rules/remove_following", rules.remove_following);
    settings.setValue("word_rules/preceding_marks", rules.preceding_marks);
    settings.setValue("word_rules/internal_marks", rules.internal_marks);
    settings.setValue("word_rules/following_marks", rules.following_marks);
}
