#ifndef WORD_RULES_H
#define WORD_RULES_H

#include <QList>
#include <QMap>
#include <QRegularExpression>
#include <QString>
#include <QStringList>

// The rules that clean up the words of a file as it is read. The user chooses them in the Preferences
// window (preferences_dialog.cpp), and they are kept from one session to the next. All are off by default.

enum class DashRule { Keep, JoinWithoutDash, JoinWithDash };
enum class DigitRule { Keep, RemoveDigits, RemoveWords };

// Every match of a regular expression is replaced. In the replacement, \1, \2... stand for the parts
// of the match that are in parentheses.
struct Replacement
{
    QString     find;
    QString     replace_with;

    QRegularExpression expression() const;
};

struct WordRules
{
    DashRule    line_final_dash = DashRule::Keep;   // for plain text only, where a word may be divided
                                                    // between two lines; this comes before everything else
    QList<Replacement> replacements;                // made in this order, before all the rules below

    bool        lower_case = false;
    DigitRule   digits = DigitRule::Keep;

    // Each rule removes only the marks that are listed with it.
    bool        remove_preceding = false;
    bool        remove_internal = false;
    bool        remove_following = false;
    QString     preceding_marks = QString::fromUtf8("\"'$([{<-*«“‘¿¡");
    QString     internal_marks  = ".,";
    QString     following_marks = QString::fromUtf8(".,?!;:\"')]}/>»”’…");

    // Is this, the last word of a line, the first half of a divided word? A dash that stands alone,
    // or a double dash, is punctuation.
    bool        divides_word(const QString& last_word) const;
    QString     join_divided_word(const QString& first_half, const QString& second_half) const;

    bool        is_active() const;                  // false if the rules change nothing
    QString     describe() const;                   // for example "make lower case; remove digits"

    // A replacement that puts a space in a word divides it, so the result can be several words, or none.
    QStringList apply(const QString& word) const;

    // Words that become the same are merged, and their counts are added.
    QMap<QString, int> apply(const QMap<QString, int>& word_counts) const;

private:
    QString     clean(QString word) const;          // all the rules except the replacements
};

WordRules   stored_word_rules();
void        store_word_rules(const WordRules& rules);

#endif // WORD_RULES_H
