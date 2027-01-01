// File > Signature Chart: asks for the cutoff, and writes the chart (signature_chart.cpp) to a LaTeX file.

#include <QApplication>
#include <QFileDialog>
#include <QInputDialog>
#include <QMessageBox>
#include <QSaveFile>

#include "Lexicon.h"
#include "mainwindow.h"
#include "Signature.h"
#include "signature_chart.h"
#include "SignatureCollection.h"

void MainWindow::write_signature_chart()
{
    CLexicon* lexicon = get_lexicon();
    CSignatureCollection* collection = lexicon->get_suffix_flag() ? lexicon->get_suffix_signatures()
                                                                  : lexicon->get_prefix_signatures();
    QList<ChartSignature> signatures;
    const QList<CSignature*> all_signatures = collection->get_map()->values();
    for (CSignature* signature : all_signatures) {
        signatures << ChartSignature{signature->get_affix_string_list(), signature->get_number_of_stems(),
                                     signature->get_robustness()};
    }
    if (signatures.isEmpty()) {
        QMessageBox::information(this, tr("Signature Chart"),
            tr("There are no signatures yet.\n\n"
               "Open a file, then find suffixes (Ctrl+S) or prefixes (Ctrl+P)."));
        return;
    }

    SignatureChart chart(signatures);
    QString question = tr("Smallest number of stems for a signature in the chart.\n\nStems\tSignatures\n");
    for (int cutoff : {5, 10, 25, 50, 100, 200}) {
        question += QString("%1\t%2\n").arg(cutoff).arg(chart.count_with_cutoff(cutoff));
    }
    bool ok = false;
    const int cutoff = QInputDialog::getInt(this, tr("Signature Chart"), question, 5, 1, 1000000, 1, &ok);
    if (!ok) { return; }

    QString path = QFileDialog::getSaveFileName(this, tr("Signature Chart"),
                                                QDir(m_analyses_folder).filePath("signature-chart.tex"),
                                                tr("LaTeX files (*.tex)"));
    if (path.isEmpty()) { return; }

    QApplication::setOverrideCursor(Qt::WaitCursor);
    chart.build(cutoff);
    chart.search();
    QApplication::restoreOverrideCursor();

    if (!chart.fits_in_latex()) {
        QMessageBox::warning(this, tr("Signature Chart"),
            tr("This chart is too wide for LaTeX, so it was not written. Try a higher number of stems.\n\n%1")
                .arg(chart.report()));
        return;
    }
    QSaveFile file(path);
    const QByteArray contents = chart.to_latex().toUtf8();
    if (!file.open(QIODevice::WriteOnly) || file.write(contents) != contents.size() || !file.commit()) {
        QMessageBox::warning(this, tr("Signature Chart"),
            tr("Cannot write %1:\n%2").arg(QDir::toNativeSeparators(path), file.errorString()));
        return;
    }
    QMessageBox::information(this, tr("Signature Chart"),
        tr("%1\n\nWritten to %2").arg(chart.report(), QDir::toNativeSeparators(path)));
}
