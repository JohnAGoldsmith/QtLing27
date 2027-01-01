#include "mainwindow.h"
#include <QApplication>
#include <QAction>
#include <QToolBar>
#include <QDebug>
#include <QShortcut>
#include "mainwindow_menubar.h"

/*!
 * \brief Initiates QActions such as open, saveAs,evaluation, etc; also creates
 * the main menubar and main toolbar for the main window.
 *
 * Pointers to these actions are stored as member variables in
 * the MainWindow class (see mainwindow.h:114-131) so that these actions may
 * be used in different parts of the main window, including the menubar and
 * toolbar. The implementation of the menubar is separated from this part of
 * code to a newly defined class called MainMenuBar (see
 * mainwindow_menubar.h/cpp).
 */
void MainWindow::createActions()
{
    /* --- FILE --- */
    // Open
    const QIcon openIcon = QIcon::fromTheme("document-open", QIcon("../../../../QtLing/images/open.png"));
    openAct = new QAction(openIcon, tr("&Open..."), this);
    openAct->setShortcuts(QKeySequence::Open);
    openAct->setStatusTip(tr("Open an existing file"));
    connect(openAct, &QAction::triggered, this, &MainWindow::ask_for_filename);

    // SaveAs
    const QIcon saveAsIcon = QIcon::fromTheme("document-save-as");
    saveAsAct = new QAction(saveAsIcon, tr("Save &As ..."), this);
    connect(saveAsAct, &QAction::triggered, this, &MainWindow::saveAs);
    saveAsAct->setShortcut(QKeySequence("Ctrl+Shift+S"));
    saveAsAct->setStatusTip(tr("Save the stems, signatures and affixes in a new folder"));

    // Signature chart
    chartAct = new QAction(tr("Signature &Chart..."), this);
    connect(chartAct, &QAction::triggered, this, &MainWindow::write_signature_chart);
    chartAct->setStatusTip(tr("Write a LaTeX chart of the signatures that contain the most robust signature"));

    // Preferences
    preferencesAct = new QAction(tr("&Preferences..."), this);
    connect(preferencesAct, &QAction::triggered, this, &MainWindow::edit_preferences);
    preferencesAct->setShortcut(QKeySequence("Ctrl+Shift+P"));
    preferencesAct->setStatusTip(tr("Change the numbers that govern the analysis"));

    // Exit
    const QIcon exitIcon = QIcon::fromTheme("application-exit");
    exitAct = new QAction(exitIcon, tr("E&xit"), this);
    connect(exitAct, &QAction::triggered, this, &QWidget::close);
    exitAct->setShortcut(QKeySequence("Ctrl+Q"));
    exitAct->setStatusTip(tr("Exit the application"));

    /* --- EDIT --- */
    // Copy
    // normal key shortcut removed, because we use it for finding compounds.
    const QIcon copyIcon = QIcon::fromTheme("edit-copy", QIcon("../../../../QtLing/images/copy.png"));
    copyAct = new QAction(copyIcon, tr("&Copy"), this);
    //copyAct->setShortcuts(QKeySequence::Copy);
    copyAct->setStatusTip(tr("Copy the selected cells of a table"));
    connect(copyAct, &QAction::triggered, this, &MainWindow::copy_selected_cells);
    // A click on the toolbar or the menu takes the focus away from the table, so we have to remember it.
    connect(qApp, &QApplication::focusChanged, this, [this](QWidget*, QWidget* now) {
        QTableView* table = qobject_cast<QTableView*>(now);
        if (table && table->window() == this) { m_last_table = table; }
    });

    // Find
    findAct = new QAction(tr("&Find in both tables"), this);
    connect(findAct, &QAction::triggered, this, &MainWindow::launch_find_dock);
    findAct->setShortcuts(QKeySequence::Find);
    findAct->setStatusTip(tr("Search for a string in the two upper tables"));

    findLeftAct = new QAction(tr("Find in upper-&Left table"), this);
    connect(findLeftAct, &QAction::triggered, this, &MainWindow::launch_find_dock);
    findAct->setStatusTip(tr("Search for a string in the upper-left table"));

    findRightAct = new QAction(tr("Find in upper-&Right table"), this);
    connect(findRightAct, &QAction::triggered, this, &MainWindow::launch_find_dock);
    findAct->setStatusTip(tr("Search for a string in the upper-right table"));


    /* --- VIEW --- */
    // Text size in the tables
    largerTextAct = new QAction(tr("&Larger Text"), this);
    connect(largerTextAct, &QAction::triggered, this, [this] { change_text_size(1); });
    largerTextAct->setShortcuts({QKeySequence("Ctrl++"), QKeySequence("Ctrl+=")});  // with or without Shift
    largerTextAct->setStatusTip(tr("Enlarge the text in the tables"));

    smallerTextAct = new QAction(tr("&Smaller Text"), this);
    connect(smallerTextAct, &QAction::triggered, this, [this] { change_text_size(-1); });
    smallerTextAct->setShortcut(QKeySequence("Ctrl+-"));
    smallerTextAct->setStatusTip(tr("Reduce the text in the tables"));

    normalTextAct = new QAction(tr("&Normal Text Size"), this);
    connect(normalTextAct, &QAction::triggered, this, [this] { change_text_size(0); });
    normalTextAct->setShortcut(QKeySequence("Ctrl+0"));
    normalTextAct->setStatusTip(tr("Return the text in the tables to its normal size"));

    // The pages of the lower pane. The button shows the name of the page that is on the screen.
    nextPageAct = new QAction(tr("Table"), this);
    connect(nextPageAct, &QAction::triggered, this, &MainWindow::show_next_lower_page);
    nextPageAct->setShortcut(QKeySequence("Ctrl+G"));
    nextPageAct->setToolTip(tr("Go to the next page of the lower pane (Ctrl+G)"));
    nextPageAct->setStatusTip(tr("Go to the next page of the lower pane"));
    addAction(nextPageAct);         // so that Ctrl+G works even if the toolbar is hidden

    /* --- HELP --- */
    // About
    aboutAct = new QAction(tr("&About"), this);
    connect(aboutAct, &QAction::triggered, this, &MainWindow::about);
    aboutAct->setStatusTip(tr("Show the application's About box"));

    // About Qt
    aboutQtAct = new QAction(tr("About &Qt"), this);
    connect(aboutQtAct, &QAction::triggered, qApp, &QApplication::aboutQt);
    aboutQtAct->setStatusTip(tr("Show the Qt library's About box"));

    /* --- EVALUATE --- */
    // Import Gold Standard
    importAct = new QAction(tr("Import &Gold Standard XML file"), this);
    connect(importAct, &QAction::triggered, this, &MainWindow::gs_read_and_parse_xml);
    importAct->setStatusTip(tr("Import and Load Gold Standard XML file"));

    // Evaluate Gold Standard XML
    evalAct = new QAction(tr("&Evaluate current lexicon using Gold Standard"), this);
    connect(evalAct, &QAction::triggered, this, &MainWindow::gs_evaluate);
    evalAct->setStatusTip(tr("Evaluate output of linguistica using Gold Standard"));
    evalAct->setDisabled(true);

    // Import Morfessor XML
    importMorfessorAct = new QAction(tr("Import &Morfessor parses"), this);
    connect(importMorfessorAct, &QAction::triggered, this, &MainWindow::read_morfessor_txt_file);
    importMorfessorAct->setStatusTip(tr("Import Morfessor output file of word parses in txt format"));

    // Evaluate Morfessor XML
    evalMorfessorAct = new QAction(tr("Evaluate Morfessor parses"), this);
    connect(evalMorfessorAct, &QAction::triggered, this, &MainWindow::gs_evaluate_morfessor);
    evalMorfessorAct->setStatusTip(tr("Evaluate imported parses using gold standard"));
    evalMorfessorAct->setDisabled(true);

    // Create Menu Bar
    m_main_menu_bar = new MainMenuBar(this);
    setMenuBar(m_main_menu_bar);


    // MDL calculation: Control M

    const QIcon MDL_Icon = QIcon::fromTheme("edit-paste", QIcon("./images/to-left.png"));
    crab_MDL_Act = new QAction(MDL_Icon, tr("&MDL"), this);
    crab_MDL_Act->setShortcut(QKeySequence(tr("Ctrl+M")));
    crab_MDL_Act->setStatusTip(tr("Compute MDL"));
    connect(crab_MDL_Act, &QAction::triggered, this, &MainWindow::do_MDL);


    // Crab Suffix Part 1: Control S
    const QIcon crab_suffix_1_Icon = QIcon::fromTheme("edit-paste", QIcon("./images/to-left.png"));
    crab_suffix_1_Act = new QAction(crab_suffix_1_Icon, tr("Find suffixes"), this);
    crab_suffix_1_Act->setShortcut(QKeySequence(tr("Ctrl+S")));
    crab_suffix_1_Act->setStatusTip(tr("Find suffixes and their signatures"));
    connect(crab_suffix_1_Act, &QAction::triggered, this, &MainWindow::do_crab1_suffixes);

    // Crab Prefix Part 1: Control P
    const QIcon crab_prefix_1_Icon = QIcon::fromTheme("edit-paste", QIcon("./images/to-right.png"));
    crab_prefix_1_Act = new QAction(crab_prefix_1_Icon, tr("Find prefixes"), this);
    crab_prefix_1_Act->setShortcut(QKeySequence(tr("Ctrl+P")));
    crab_prefix_1_Act->setStatusTip(tr("Find prefixes and their signatures"));
    connect(crab_prefix_1_Act, &QAction::triggered, this, &MainWindow::do_crab1_prefixes);

    // Create Tool Bar
    QToolBar* fileToolBar = addToolBar(tr("File"));
    fileToolBar->addAction(openAct);
    QToolBar* editToolBar = addToolBar(tr("Edit"));
    editToolBar->addAction(copyAct);

    editToolBar->addAction(crab_suffix_1_Act);
    editToolBar->addAction(crab_prefix_1_Act);
    editToolBar->addAction(crab_MDL_Act);
    QToolBar* pageToolBar = addToolBar(tr("Lower pane"));
    pageToolBar->addAction(nextPageAct);


 }
