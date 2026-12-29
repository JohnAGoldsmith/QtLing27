#ifndef WORD_RULES_H
#define WORD_RULES_H

#include <QMap>
#include <QString>

// The rules that clean up the words of a file as it is read. The user chooses them in the Preferences
// window (preferences_dialog.cpp), and they are kept from one session to the next. All are off by default.

enum class DigitRule { Keep, RemoveDigits, RemoveWords };

struct WordRules
{
    bool        lower_case = false;
    DigitRule   digits = DigitRule::Keep;

    // Each rule removes only the marks that are listed with it.
    bool        remove_preceding = false;
    bool        remove_internal = false;
    bool        remove_following = false;
    QString     preceding_marks = QString::fromUtf8("\"'$([{<-*«“‘¿¡");
    QString     internal_marks  = ".,";
    QString     following_marks = QString::fromUtf8(".,?!;:\"')]}/>»”’…");

    bool        is_active() const;                  // false if the rules change nothing
    QString     describe() const;                   // for example "make lower case; remove digits"
    QString     apply(QString word) const;          // empty if nothing is left of the word

    // Words that become the same are merged, and their counts are added.
    QMap<QString, int> apply(const QMap<QString, int>& word_counts) const;
};

WordRules   stored_word_rules();
void        store_word_rules(const WordRules& rules);

#endif // WORD_RULES_H
