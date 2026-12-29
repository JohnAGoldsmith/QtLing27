#include <QApplication>
#include "Lexicon.h"
#include "parameters.h"
#include "WordCollection.h"

/**
 * @brief CLexicon::Crab_3
 *
 */
void CLexicon::Crab_3()
{
    find_all_suffixal_sigpairs();

    repair_low_entropy_signatures();

    m_suffix_flag?
        m_Signatures->calculate_sig_robustness():
        m_PrefixSignatures->calculate_sig_robustness();

    test_json_functionality();
}

/*
 * Signatures whose stems tend to end in the same letters may have been cut too far to the right:
 * NULL=r, with stems in -e, should be e=er. (For prefixes, everything is in mirror image:
 * the letters are those that begin the stems.)
 *
 * 1. A lenient test: only signatures whose entropy of stem-final letters is at most
 *    entropy_to_enter (1.5, unless the user changes it) go on to the real test.
 *
 * 2. The real test is a local computation of the change in description length, in letters.
 *    For n = 1, 2, 3 (or up to longest_ngram) take the most frequent n-gram that ends the stems, and let A be the number
 *    of stems that end with it. Shift the n-gram from those stems to the affixes.
 *      Saved: (A-1) * n. The n-gram was written A times, and is now written once.
 *      Paid:  the other stems leave the signature, and their words have no parse, so that each
 *             word pays for all its letters. For a stem of length t in a signature with k affixes,
 *             that is k*t + (letters in the affixes), in place of t.
 *    The n that saves most is chosen, if it saves anything at all.
 */
namespace {

struct Shift {
    int           saved = 0;        // in letters; no shift unless it is positive
    QString       ngram;
    QList<QString> shifted_stems;
    QList<QString> dropped_stems;
};

Shift find_best_shift(CSignature* pSig, bool suffix_flag, int minimum_stem_length, int longest_ngram)
{
    const QStringList affixes = pSig->get_affix_string_list();
    int letters_in_affixes = 0;
    for (const QString& affix : affixes) {
        if (affix != "NULL") { letters_in_affixes += affix.length(); }
    }
    Shift best;
    for (int n = 1; n <= longest_ngram; n++) {
        QMap<QString, QStringList> stems_with_ngram;
        for (CStem* pStem : std::as_const(*pSig->get_stems())) {
            const QString stem = pStem->get_key();
            if (stem.contains(':') || stem.length() < minimum_stem_length + n) { continue; }
            stems_with_ngram[suffix_flag ? stem.right(n) : stem.left(n)].append(stem);
        }
        Shift shift;
        for (auto iter = stems_with_ngram.cbegin(); iter != stems_with_ngram.cend(); ++iter) {
            if (iter.value().size() > shift.shifted_stems.size()) {
                shift.ngram = iter.key();
                shift.shifted_stems = iter.value();
            }
        }
        shift.saved = (shift.shifted_stems.size() - 1) * n;
        const QSet<QString> shifted(shift.shifted_stems.cbegin(), shift.shifted_stems.cend());
        for (CStem* pStem : std::as_const(*pSig->get_stems())) {
            const QString stem = pStem->get_key();
            // a stem such as "ment:1" is a piece made by Crab_4, not part of a word: leave it alone
            if (stem.contains(':') || shifted.contains(stem)) { continue; }
            shift.dropped_stems.append(stem);
            shift.saved -= (affixes.size() - 1) * stem.length() + letters_in_affixes;
        }
        if (shift.saved > best.saved) { best = shift; }
    }
    return best;
}

} // namespace

void CLexicon::repair_low_entropy_signatures()
{
    record_step("Repair low-entropy signatures (Ctrl+4)", {"entropy_to_enter", "longest_shift"});
    const double entropy_to_enter = parameter_value("entropy_to_enter");
    const int    longest_ngram    = parameter_value("longest_shift");

    CSignatureCollection * signatures = get_active_signature_collection();
    initialize_progress(signatures->get_count());
    replace_parse_pairs_from_current_signature_structure();

    int tested_count = 0, shifted_count = 0, progress_count = 0;
    QList<CParse*> new_parses;
    foreach (CSignature* pSig, signatures->get_map()->values()){
        if (++progress_count % 1000 == 0){ mark_progress(progress_count);}
        const QString sig_string = pSig->get_key();
        // an affix such as "ment:1" points to a piece made by Crab_4, and must keep its name
        if (sig_string.contains(':') || pSig->get_stem_entropy() > entropy_to_enter ){ continue; }
        tested_count++;
        const Shift shift = find_best_shift(pSig, m_suffix_flag, M_MINIMUM_STEM_LENGTH, longest_ngram);
        if (shift.saved <= 0){ continue; }
        shifted_count++;

        const QStringList affixes = pSig->get_affix_string_list();
        for (const QString& affix : affixes){
            for (const QString& stem : shift.dropped_stems){
                CParse parse(stem, affix, m_suffix_flag);
                remove_parse(&parse);
            }
            const QString old_affix = affix == "NULL" ? QString() : affix;
            const QString new_affix = m_suffix_flag ? shift.ngram + old_affix : old_affix + shift.ngram;
            for (const QString& stem : shift.shifted_stems){
                CParse parse(stem, affix, m_suffix_flag);
                remove_parse(&parse);
                const QString new_stem = m_suffix_flag ? stem.chopped(shift.ngram.length()) : stem.mid(shift.ngram.length());
                new_parses.append(new CParse(new_stem, new_affix, m_suffix_flag));
            }
        }
    }
    // added only now, so that a parse made from one signature is not removed on account of another
    foreach (CParse* parse, new_parses){ add_parse(parse); }

    step3_from_parses_to_stem2sig_maps(QString("Shift morpheme boundary"));
    step4_create_signatures(QString("Shift morpheme boundary"));

    m_StatusBar->showMessage(QString("Crab 3: %1 signatures tested, %2 shifted.").arg(tested_count).arg(shifted_count));
}
