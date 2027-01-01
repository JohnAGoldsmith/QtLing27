// The lower pane of the main window shows one page at a time: the table, or one of the graphics.
// Ctrl+G and the button on the toolbar go to the next page, and from the last one back to the table.
// To add a page, call add_lower_page() in create_lower_pages().

#include <QAction>
#include <QSplitter>
#include <QStackedWidget>

#include "graphics.h"
#include "letter_distribution_view.h"
#include "mainwindow.h"
#include "signature_similarity_view.h"
#include "table_views.h"

void MainWindow::add_lower_page(QWidget* page, const QString& name)
{
    page->setWindowTitle(name);         // not displayed as a title; the button takes the name from it
    m_lower_pages->addWidget(page);
}

QWidget* MainWindow::create_lower_pages()
{
    m_lower_pages = new QStackedWidget;
    add_lower_page(m_tableView_lower, tr("Table"));
    add_lower_page(m_graphics_view, tr("Signature graph"));
    m_letter_view = new letter_distribution_view(this);
    add_lower_page(m_letter_view, tr("Letter distributions"));
    m_similarity_view = new signature_similarity_view(this);
    add_lower_page(m_similarity_view, tr("Similarity"));
    follow_signature_selections();
    return m_lower_pages;
}

void MainWindow::show_next_lower_page()
{
    show_lower_page((m_lower_pages->currentIndex() + 1) % m_lower_pages->count());
}

void MainWindow::show_lower_page(int page_number)
{
    m_lower_pages->setCurrentIndex(page_number);
    QWidget* page = m_lower_pages->currentWidget();
    nextPageAct->setText(page->windowTitle());

    m_graphic_display_flag = (page == m_graphics_view);
    if (page == m_graphics_view) {
        m_graphics_view->centerOn(0,1000);// this should be fixed so that the initial showing of the graphic is done right.
    }
    if (page == m_tableView_lower) {
        m_rightSplitter->setSizes({500, 200});
    } else {
        m_rightSplitter->setFocus();
        m_rightSplitter->setSizes({200, 500});
    }
}

// The graphic that is showing, or nullptr if it is the table.
lxa_graphics_view* MainWindow::current_graphics_view() const
{
    return dynamic_cast<lxa_graphics_view*>(m_lower_pages->currentWidget());
}
