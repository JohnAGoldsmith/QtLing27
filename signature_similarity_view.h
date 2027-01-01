#ifndef SIGNATURE_SIMILARITY_VIEW_H
#define SIGNATURE_SIMILARITY_VIEW_H

#include <QLabel>
#include <QStringList>
#include <QTableWidget>
#include <QTimer>
#include <QWidget>

class MainWindow;

// The page of the lower pane that compares signatures with the same number of affixes.
// It follows the names of signatures that are selected in an upper table:
//      one:            the signatures most similar to it
//      two:            the similarity of each affix of one to each affix of the other
//      three or more:  the similarity of each signature to each of the others
class signature_similarity_view : public QWidget
{
    MainWindow*                 m_main_window;
    QLabel*                     m_heading;
    QTableWidget*               m_table;
    QTimer                      m_timer;

    void                        update_now();
    void                        show_most_similar(const QString& signature);
    void                        show_pair(const QString& signature_1, const QString& signature_2);
    void                        show_all_pairs(const QStringList& signatures);

protected:
    void                        showEvent(QShowEvent*) override;

public:
    explicit signature_similarity_view(MainWindow*);

    // Brings the page up to date once the present event, or the present analysis, is finished.
    void                        update_soon()                   { m_timer.start(0); }

    QTableWidget*               get_table() const               { return m_table; }
    QString                     get_heading() const             { return m_heading->text(); }
};

#endif // SIGNATURE_SIMILARITY_VIEW_H
