#ifndef LETTER_DISTRIBUTION_VIEW_H
#define LETTER_DISTRIBUTION_VIEW_H

#include <QList>
#include <QTimer>

#include "graphics.h"
#include "letter_distribution.h"

// The page of the lower pane that shows the distribution of letters in the corpus, and below it
// the distribution of the stem-final letters (stem-initial, for prefixes) of the signatures
// whose names are selected in an upper table.
// The width of a box is the frequency of its letter. A letter begins at the same place in every row.
class letter_distribution_view : public lxa_graphics_view
{
    QTimer                      m_timer;
    QList<LetterDistribution>   m_distributions;
    QList<QChar>                m_letters;          // those with a box of their own, in order of frequency in the corpus
    QList<QChar>                m_other;            // the rest

    void                        update_now();
    void                        draw();

protected:
    void                        resizeEvent(QResizeEvent*) override;
    void                        showEvent(QShowEvent*) override;

public:
    explicit letter_distribution_view(MainWindow*);

    // Brings the page up to date once the present event, or the present analysis, is finished.
    void                        update_soon()                   { m_timer.start(0); }

    const QList<LetterDistribution>& get_distributions() const  { return m_distributions; }
    const QList<QChar>&         get_letters() const             { return m_letters; }
};

#endif // LETTER_DISTRIBUTION_VIEW_H
