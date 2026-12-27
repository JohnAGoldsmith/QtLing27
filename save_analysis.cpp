// Save As: writes the current analysis to a new folder of plain text files.
// Nothing that already exists is ever overwritten.

#include <QCoreApplication>
#include <QDateTime>
#include <QDir>
#include <QFile>
#include <QFileDialog>
#include <QFileInfo>
#include <QMessageBox>
#include <QSettings>
#include <QStatusBar>
#include <QTextStream>
#include <algorithm>

#include "Lexicon.h"
#include "mainwindow.h"
#include "Signature.h"
#include "SignatureCollection.h"
#include "Stem.h"
#include "StemCollection.h"
#include "WordCollection.h"

namespace {

// Creates a new text file; fails if a file of that name exists or if writing fails.
bool write_new_file(const QString& path, const QString& contents, QString& error)
{
    QFile file(path);
    if (!file.open(QIODevice::WriteOnly | QIODevice::NewOnly | QIODevice::Text)) {
        error = QObject::tr("Cannot create %1:\n%2").arg(QDir::toNativeSeparators(path), file.errorString());
        return false;
    }
    const QByteArray bytes = contents.toUtf8();
    if (file.write(bytes) != bytes.size() || !file.flush()) {
        error = QObject::tr("Cannot write %1:\n%2").arg(QDir::toNativeSeparators(path), file.errorString());
        return false;
    }
    return true;
}

// Writes the signatures, stems and affixes for one side of the word (suffixes or prefixes).
bool write_one_side(const QDir& folder, const QString& side, const QString& affix_file,
                    CSignatureCollection* signature_collection, CStemCollection* stem_collection,
                    QString& summary, QString& error)
{
    // Sort a copy, so that saving does not disturb the order of what is on screen.
    QList<CSignature*> signature_list = signature_collection->get_map()->values();
    std::sort(signature_list.begin(), signature_list.end(), [](CSignature* a, CSignature* b) {
        if (a->get_robustness() != b->get_robustness()) return a->get_robustness() > b->get_robustness();
        return a->get_key() < b->get_key();
    });

    QMap<QString, QStringList>  signatures_of_stem;
    QMap<QString, int>          signature_count_of_affix;
    QMap<QString, int>          stem_count_of_affix;

    QString signature_text;
    QTextStream signature_stream(&signature_text);
    signature_stream << "signature\tstems\trobustness\n";
    for (CSignature* signature : std::as_const(signature_list)) {
        const QString key = signature->get_key();
        signature_stream << key << '\t' << signature->get_number_of_stems() << '\t'
                         << signature->get_robustness() << '\n';
        for (CStem* stem : std::as_const(*signature->get_stems())) {
            signatures_of_stem[stem->get_key()].append(key);
        }
        for (const QString& affix : signature->get_affix_string_list()) {
            signature_count_of_affix[affix] += 1;
            stem_count_of_affix[affix] += signature->get_number_of_stems();
        }
    }
    signature_stream.flush();

    QString stem_text;
    QTextStream stem_stream(&stem_text);
    stem_stream << "stem\tsignature\n";
    const QStringList stem_names = stem_collection->get_map()->keys();
    for (const QString& stem : stem_names) {
        stem_stream << stem << '\t' << signatures_of_stem.value(stem).join(' ') << '\n';
    }
    stem_stream.flush();

    QStringList affixes = signature_count_of_affix.keys();
    std::sort(affixes.begin(), affixes.end(), [&](const QString& a, const QString& b) {
        const int stems_a = stem_count_of_affix.value(a), stems_b = stem_count_of_affix.value(b);
        return stems_a != stems_b ? stems_a > stems_b : a < b;
    });
    QString affix_text;
    QTextStream affix_stream(&affix_text);
    affix_stream << side << "\tstems\tsignatures\n";
    for (const QString& affix : std::as_const(affixes)) {
        affix_stream << affix << '\t' << stem_count_of_affix.value(affix) << '\t'
                     << signature_count_of_affix.value(affix) << '\n';
    }
    affix_stream.flush();

    summary += QObject::tr("\nAnalysis into stems and %1:\n"
                           "  signatures: %2\n  stems: %3\n  %1: %4\n")
                   .arg(affix_file).arg(signature_list.size()).arg(stem_names.size()).arg(affixes.size());

    return write_new_file(folder.filePath(side + "_signatures.txt"), signature_text, error)
        && write_new_file(folder.filePath(side + "_stems.txt"), stem_text, error)
        && write_new_file(folder.filePath(affix_file + ".txt"), affix_text, error);
}

} // namespace

// Writes everything computed so far into a new folder. Fails if the folder already exists.
bool MainWindow::write_analysis(const QString& folder_name, QString& error)
{
    CLexicon* lexicon = get_lexicon();
    if (!QDir().mkdir(folder_name)) {
        error = QFileInfo::exists(folder_name)
                ? tr("%1 already exists.").arg(QDir::toNativeSeparators(folder_name))
                : tr("Cannot create the folder %1.").arg(QDir::toNativeSeparators(folder_name));
        return false;
    }
    const QDir folder(folder_name);

    QString info = tr("Analysis saved by QtLing27 on %1\n\nInput:\n")
                       .arg(QDateTime::currentDateTime().toString("yyyy-MM-dd HH:mm"));
    for (const QString& input_file : std::as_const(m_input_files)) {
        const QFileInfo file_info(input_file);
        info += tr("  file: %1\n").arg(QDir::toNativeSeparators(input_file));
        info += file_info.exists() ? tr("  file length: %1 bytes\n").arg(file_info.size())
                                   : tr("  file length: unknown (the file is no longer there)\n");
    }
    if (m_input_files.isEmpty()) info += tr("  file: unknown\n");
    info += tr("  distinct words: %1\n  total words, counting repetitions: %2\n")
                .arg(lexicon->get_words()->get_count()).arg(lexicon->get_words()->get_token_count());

    if (lexicon->get_suffix_signatures()->get_count() > 0
            && !write_one_side(folder, "suffix", "suffixes", lexicon->get_suffix_signatures(),
                               lexicon->get_suffixal_stems(), info, error)) return false;
    if (lexicon->get_prefix_signatures()->get_count() > 0
            && !write_one_side(folder, "prefix", "prefixes", lexicon->get_prefix_signatures(),
                               lexicon->get_prefixal_stems(), info, error)) return false;

    return write_new_file(folder.filePath("info.txt"), info, error);
}

// Asks for a name until the user gives one that is not in use, or cancels.
bool MainWindow::saveAs()
{
    CLexicon* lexicon = get_lexicon();
    if (lexicon->get_suffix_signatures()->get_count() == 0
            && lexicon->get_prefix_signatures()->get_count() == 0) {
        QMessageBox::information(this, tr("Save As"),
            tr("There is no analysis to save yet.\n\n"
               "Open a file, then find suffixes (Ctrl+S) or prefixes (Ctrl+P)."));
        return false;
    }

    QSettings settings(QCoreApplication::organizationName(), QCoreApplication::applicationName());
    QDir start(settings.value("save_folder", QDir::homePath()).toString());
    if (!start.exists()) start = QDir::home();

    const QString base = (m_input_files.isEmpty() ? QString("lxa")
                          : QFileInfo(m_input_files.last()).completeBaseName()) + "-analysis";
    QString suggestion = base;
    for (int n = 2; start.exists(suggestion); n++) suggestion = base + "-" + QString::number(n);

    QString folder_name = start.filePath(suggestion);
    while (true) {
        folder_name = QFileDialog::getSaveFileName(this, tr("Save the analysis in a new folder named"),
                                                   folder_name, QString(), nullptr,
                                                   QFileDialog::DontConfirmOverwrite);
        if (folder_name.isEmpty()) return false;
        if (!QFileInfo::exists(folder_name)) break;
        QMessageBox::warning(this, tr("Save As"),
            tr("%1 already exists, and nothing will be overwritten.\n\nPlease choose another name.")
                .arg(QDir::toNativeSeparators(folder_name)));
    }

    QString error;
    if (!write_analysis(folder_name, error)) {
        QMessageBox::warning(this, tr("Save As"), tr("The analysis was not completely saved.\n\n%1").arg(error));
        return false;
    }
    settings.setValue("save_folder", QFileInfo(folder_name).absolutePath());
    statusBar()->showMessage(tr("Analysis saved in %1").arg(QDir::toNativeSeparators(folder_name)), 10000);
    return true;
}
