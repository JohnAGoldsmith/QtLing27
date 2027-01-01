// The list of keyboard shortcuts that is always visible across the bottom of the main window.
// List here only shortcuts that work. They are defined in mainwindow_actions.cpp
// and in MainWindow::keyPressEvent().

#include <QGridLayout>
#include <QLabel>
#include <QScrollArea>

#include "mainwindow.h"

QWidget* MainWindow::create_shortcuts_panel()
{
    struct Shortcut { QString key; QString meaning; };      // an empty key marks a heading
    const QList<QList<Shortcut>> columns = {
        {
            {"", tr("Files")},
            {"Ctrl+O",       tr("Open a file")},
            {"Ctrl+D",       tr("Open the last file again")},
            {"Ctrl+Shift+S", tr("Save the analysis")},
            {"Ctrl+Shift+P", tr("Preferences")},
            {"Ctrl+Q",       tr("Quit")},
            {"", tr("Display")},
            {"Ctrl+,",       tr("Show suffix signatures")},
            {"Ctrl+.",       tr("Show prefix signatures")},
            {"Ctrl+G",       tr("Next page: table, graph, letters, similarity")},
            {"Ctrl++, Ctrl+-", tr("Larger or smaller text")},
        }, {
            {"", tr("Analysis")},
            {"Ctrl+S",       tr("Find suffixes")},
            {"Ctrl+P",       tr("Find prefixes")},
            {"Ctrl+2",       tr("Good signatures inside bad (slow)")},
            {"Ctrl+3",       tr("Good signatures inside bad (fast)")},
            {"Ctrl+4",       tr("Repair low-entropy signatures")},
            {"Ctrl+5",       tr("Split complex morphemes")},
            {"Ctrl+C",       tr("Find compounds")},
            {"Ctrl+8",       tr("Sublexicon, in a new window")},
            {"Ctrl+M",       tr("Compute MDL and save it")},
        }, {
            {"", tr("In the graph")},
            {"Ctrl+;",       tr("Zoom in")},
            {"Ctrl+L",       tr("Zoom out")},
            {"Ctrl+U",       tr("Columns wider")},
            {"Ctrl+I",       tr("Columns narrower")},
            {"Ctrl+J",       tr("Rows farther apart")},
            {"Ctrl+K",       tr("Rows closer")},
            {"Ctrl+Y",       tr("Slide chosen signatures left (on/off)")},
        }
    };

    QWidget* contents = new QWidget;
    QGridLayout* grid = new QGridLayout(contents);
    grid->setVerticalSpacing(1);
    grid->setHorizontalSpacing(10);
    grid->setContentsMargins(8, 4, 8, 4);
    for (int c = 0; c < columns.size(); c++) {
        for (int row = 0; row < columns[c].size(); row++) {
            const Shortcut& shortcut = columns[c][row];
            if (shortcut.key.isEmpty()) {
                grid->addWidget(new QLabel("<b>" + shortcut.meaning.toHtmlEscaped() + "</b>"), row, 2 * c, 1, 2);
            } else {
                grid->addWidget(new QLabel(shortcut.key), row, 2 * c);
                grid->addWidget(new QLabel(shortcut.meaning), row, 2 * c + 1);
            }
        }
        grid->setColumnStretch(2 * c + 1, 1);
    }

    QScrollArea* panel = new QScrollArea(this);
    panel->setObjectName("shortcuts_panel");
    panel->setWidget(contents);
    panel->setWidgetResizable(true);
    panel->setFocusPolicy(Qt::NoFocus);     // the keyboard must stay with the main window
    return panel;
}
