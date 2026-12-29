#include "word_rules.h"

#include <QCoreApplication>
#include <QObject>
#include <QSettings>
#include <QStringList>
#include <algorithm>

bool WordRules::is_active() const
{
    return lower_case || digits != DigitRule::Keep
        || (remove_preceding && !preceding_marks.isEmpty())
        || (remove_internal && !internal_marks.isEmpty())
        || (remove_following && !following_marks.isEmpty());
}

QString WordRules::describe() const
{
    if (!is_active()) { return QObject::tr("none"); }
    QStringList rules;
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

QString WordRules::apply(QString word) const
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
        const QString word = apply(iter.key());
        if (!word.isEmpty()) { new_counts[word] += iter.value(); }
    }
    return new_counts;
}

WordRules stored_word_rules()
{
    const QSettings settings(QCoreApplication::organizationName(), QCoreApplication::applicationName());
    WordRules rules;    // begins with the defaults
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
