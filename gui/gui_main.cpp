// ---------------------------------------------------------------
// gui_main.cpp  -  Qt Widgets front end for FindIt NUST
//
// Uses the SAME modules as the console app:
//   storage (Tooba)  search (Alayina)  validation + claims (Ahmed)
// No logic is duplicated here: this file only draws windows and calls
// addItem / filterItems / findMatches / submitClaimCore / approveClaimCore ...
// The console program (main.cpp -> findit.exe) is not affected.
// Run it from the project root so the data/ folder is found.
// ---------------------------------------------------------------
#include <QApplication>
#include <QMainWindow>
#include <QTabWidget>
#include <QStackedWidget>
#include <QTableWidget>
#include <QHeaderView>
#include <QLineEdit>
#include <QComboBox>
#include <QSpinBox>
#include <QPushButton>
#include <QLabel>
#include <QPlainTextEdit>
#include <QFormLayout>
#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QGroupBox>
#include <QMessageBox>
#include <QDate>
#include <QStatusBar>
#include <filesystem>

#include "models.h"
#include "storage.h"
#include "search.h"
#include "validation.h"
#include "claims_admin.h"
#include "claims_core.h"

static Item  items[MAX_ITEMS];
static Claim claims[MAX_CLAIMS];
static int itemCount = 0, claimCount = 0;

// Same lists as validation.cpp (keep them identical if that file changes).
static const char* CATEGORY_LIST[NUM_CATEGORIES] = {
    "Electronics", "ID Card / Documents", "Keys", "Bottle / Tumbler",
    "Stationery / Calculator", "Bag / Wallet", "Other" };
static const char* LOCATION_LIST[NUM_LOCATIONS] = {
    "SEECS", "NBS", "SADA", "SMME", "Central Library",
    "C1", "C2", "Concordia", "Hostels", "Other" };

static QString q(const std::string& s) { return QString::fromStdString(s); }
static std::string s(const QString& t) { return t.trimmed().toStdString(); }

static QTableWidget* makeTable(const QStringList& headers)
{
    QTableWidget* t = new QTableWidget(0, headers.size());
    t->setHorizontalHeaderLabels(headers);
    t->setEditTriggers(QAbstractItemView::NoEditTriggers);
    t->setSelectionBehavior(QAbstractItemView::SelectRows);
    t->setSelectionMode(QAbstractItemView::SingleSelection);
    t->setAlternatingRowColors(true);
    t->verticalHeader()->hide();
    t->horizontalHeader()->setStretchLastSection(true);
    return t;
}
static void addRow(QTableWidget* t, const QStringList& cells)
{
    int r = t->rowCount();
    t->insertRow(r);
    for (int i = 0; i < cells.size(); i++)
        t->setItem(r, i, new QTableWidgetItem(cells[i]));
}
// ID stored in column 0 of the selected row, or -1.
static int selectedId(QTableWidget* t)
{
    int row = t->currentRow();
    if (row < 0 || !t->item(row, 0)) return -1;
    return t->item(row, 0)->text().toInt();
}
static QStringList publicCells(const Item& it)
{
    return { QString::number(it.id), q(it.type), q(it.category), q(it.description),
             q(it.colour), q(it.location), q(it.date), q(it.status), q(it.contact) };
}
static const QStringList PUBLIC_HEADERS = { "ID", "Type", "Category", "Description",
                                            "Colour", "Location", "Date", "Status", "Contact" };

// Returns "" if fine, otherwise a message about the field.
static QString checkText(const QString& value, const QString& label)
{
    if (value.trimmed().isEmpty()) return label + " cannot be blank.";
    if (value.contains('|'))       return label + " cannot contain the '|' character.";
    return "";
}

class MainWindow : public QMainWindow
{
    QTabWidget* tabs;
    // Browse
    QLineEdit *fKeywords, *fFrom, *fTo;
    QComboBox *fType, *fLocation;
    QTableWidget* browseTable;
    QLabel* browseInfo;
    // Report
    QComboBox *rType, *rCategory, *rLocation;
    QLineEdit *rDesc, *rColour, *rDate, *rContact, *rQuestion, *rAnswer;
    // Matches
    QSpinBox* mId;
    QTableWidget* matchTable;
    QLabel* matchInfo;
    // Claim
    QSpinBox* cId;
    QLabel* cInfo;
    QLineEdit *cName, *cContact, *cAnswer;
    // Admin
    QStackedWidget* adminStack;
    QLineEdit* adminPw;
    QLabel* adminMsg;
    QPushButton* loginBtn;
    int attempts = 0;
    QTableWidget *pendingTable, *adminItems, *adminClaims;
    QLabel* reviewInfo;
    QPushButton *approveBtn, *rejectBtn;
    QPlainTextEdit* summaryText;

public:
    MainWindow()
    {
        setWindowTitle("FindIt NUST - Lost & Found");
        resize(1050, 640);
        tabs = new QTabWidget;
        setCentralWidget(tabs);
        tabs->addTab(buildBrowse(),  "Browse && Search");
        tabs->addTab(buildReport(),  "Report an Item");
        tabs->addTab(buildMatches(), "Find Matches");
        tabs->addTab(buildClaim(),   "Claim a Found Item");
        tabs->addTab(buildAdmin(),   "Admin");
        refreshAll();
    }

#ifdef GUI_SCREENSHOT
    void screenshotAll(const QString& prefix)
    {
        show();
        for (int i = 0; i < tabs->count(); i++)
        {
            tabs->setCurrentIndex(i);
            QApplication::processEvents();
            grab().save(prefix + QString::number(i) + ".png");
        }
        adminStack->setCurrentIndex(1);
        tabs->setCurrentIndex(4);
        pendingTable->selectRow(0);
        QApplication::processEvents();
        grab().save(prefix + "admin_panel.png");
    }
#endif

private:
    // ============================================================
    // Browse & Search
    // ============================================================
    QWidget* buildBrowse()
    {
        QWidget* page = new QWidget;
        QVBoxLayout* v = new QVBoxLayout(page);

        QGroupBox* box = new QGroupBox("Search filters (leave empty to ignore)");
        QHBoxLayout* h = new QHBoxLayout(box);
        fKeywords = new QLineEdit; fKeywords->setPlaceholderText("e.g. black calculator");
        fType = new QComboBox; fType->addItems({ "Any type", "Lost", "Found" });
        fLocation = new QComboBox; fLocation->addItem("Any location");
        for (int i = 0; i < NUM_LOCATIONS; i++) fLocation->addItem(LOCATION_LIST[i]);
        fFrom = new QLineEdit; fFrom->setPlaceholderText("From YYYY-MM-DD"); fFrom->setMaximumWidth(130);
        fTo   = new QLineEdit; fTo->setPlaceholderText("To YYYY-MM-DD");     fTo->setMaximumWidth(130);
        QPushButton* go = new QPushButton("Search");
        QPushButton* reset = new QPushButton("Reset");
        h->addWidget(new QLabel("Keywords:")); h->addWidget(fKeywords, 1);
        h->addWidget(fType); h->addWidget(fLocation);
        h->addWidget(fFrom); h->addWidget(fTo);
        h->addWidget(go); h->addWidget(reset);
        v->addWidget(box);

        browseTable = makeTable(PUBLIC_HEADERS);
        v->addWidget(browseTable, 1);
        browseInfo = new QLabel;
        v->addWidget(browseInfo);

        connect(go, &QPushButton::clicked, this, [this] { runSearch(); });
        connect(fKeywords, &QLineEdit::returnPressed, this, [this] { runSearch(); });
        connect(reset, &QPushButton::clicked, this, [this] {
            fKeywords->clear(); fFrom->clear(); fTo->clear();
            fType->setCurrentIndex(0); fLocation->setCurrentIndex(0);
            runSearch();
        });
        return page;
    }

    void runSearch()
    {
        SearchFilter f;
        f.keywords = s(fKeywords->text());
        if (fType->currentIndex() == 1) f.type = TYPE_LOST;
        if (fType->currentIndex() == 2) f.type = TYPE_FOUND;
        if (fLocation->currentIndex() > 0) f.location = LOCATION_LIST[fLocation->currentIndex() - 1];
        f.dateFrom = s(fFrom->text());
        f.dateTo   = s(fTo->text());
        if ((f.dateFrom != "" && !isValidDate(f.dateFrom)) || (f.dateTo != "" && !isValidDate(f.dateTo)))
        { browseInfo->setText("Dates must be real dates written as YYYY-MM-DD."); return; }
        if (f.dateFrom != "" && f.dateTo != "" && f.dateTo < f.dateFrom)
        { browseInfo->setText("The 'To' date cannot be before the 'From' date."); return; }

        int results[MAX_ITEMS];
        int n = filterItems(items, itemCount, f, results);
        browseTable->setRowCount(0);
        for (int i = 0; i < n; i++) addRow(browseTable, publicCells(items[results[i]]));
        browseTable->resizeColumnsToContents();
        browseInfo->setText(QString("%1 item(s) shown out of %2.").arg(n).arg(itemCount));
    }

    // ============================================================
    // Report an item
    // ============================================================
    QWidget* buildReport()
    {
        QWidget* page = new QWidget;
        QVBoxLayout* v = new QVBoxLayout(page);
        QFormLayout* form = new QFormLayout;
        rType = new QComboBox; rType->addItems({ "Lost", "Found" });
        rCategory = new QComboBox; for (int i = 0; i < NUM_CATEGORIES; i++) rCategory->addItem(CATEGORY_LIST[i]);
        rDesc = new QLineEdit; rDesc->setPlaceholderText("e.g. Black Casio calculator with a cracked corner");
        rColour = new QLineEdit;
        rLocation = new QComboBox; for (int i = 0; i < NUM_LOCATIONS; i++) rLocation->addItem(LOCATION_LIST[i]);
        rDate = new QLineEdit(QDate::currentDate().toString("yyyy-MM-dd"));
        rContact = new QLineEdit; rContact->setPlaceholderText("phone or email");
        rQuestion = new QLineEdit; rQuestion->setPlaceholderText("Question only the real owner can answer");
        rAnswer = new QLineEdit; rAnswer->setPlaceholderText("Correct answer (private, admin only)");
        form->addRow("I have:", rType);
        form->addRow("Category:", rCategory);
        form->addRow("Description:", rDesc);
        form->addRow("Colour:", rColour);
        form->addRow("Location:", rLocation);
        form->addRow("Date (YYYY-MM-DD):", rDate);
        form->addRow("Your contact:", rContact);
        form->addRow("Verification question:", rQuestion);
        form->addRow("Correct answer:", rAnswer);
        v->addLayout(form);
        QPushButton* submit = new QPushButton("Submit report");
        v->addWidget(submit, 0, Qt::AlignLeft);
        v->addStretch(1);

        auto syncType = [this] {
            bool found = (rType->currentText() == "Found");
            rQuestion->setEnabled(found); rAnswer->setEnabled(found);
            if (!found) { rQuestion->clear(); rAnswer->clear(); }
        };
        connect(rType, &QComboBox::currentTextChanged, this, syncType);
        syncType();
        connect(submit, &QPushButton::clicked, this, [this] { submitReport(); });
        return page;
    }

    void submitReport()
    {
        bool found = (rType->currentText() == "Found");
        QString err = checkText(rDesc->text(), "Description");
        if (err.isEmpty()) err = checkText(rColour->text(), "Colour");
        if (err.isEmpty()) err = checkText(rContact->text(), "Contact");
        if (err.isEmpty() && found) err = checkText(rQuestion->text(), "Verification question");
        if (err.isEmpty() && found) err = checkText(rAnswer->text(), "Correct answer");
        if (err.isEmpty() && !isValidDate(s(rDate->text()))) err = "Enter a real date as YYYY-MM-DD.";
        if (!err.isEmpty()) { QMessageBox::warning(this, "Check your input", err); return; }

        Item it;
        it.id = 0;
        it.type = found ? TYPE_FOUND : TYPE_LOST;
        it.status = STATUS_OPEN;
        it.category = CATEGORY_LIST[rCategory->currentIndex()];
        it.description = s(rDesc->text());
        it.colour = s(rColour->text());
        it.location = LOCATION_LIST[rLocation->currentIndex()];
        it.date = s(rDate->text());
        it.contact = s(rContact->text());
        it.secretQuestion = found ? s(rQuestion->text()) : "";
        it.secretAnswer   = found ? s(rAnswer->text())   : "";

        int id = addItem(items, itemCount, it);
        if (id == -1) { QMessageBox::critical(this, "Full", "The system is full. The report was not saved."); return; }
        QMessageBox::information(this, "Report saved",
                                 QString("Your item ID is %1. Please remember it.").arg(id));
        rDesc->clear(); rColour->clear(); rContact->clear(); rQuestion->clear(); rAnswer->clear();
        refreshAll();
    }

    // ============================================================
    // Find matches
    // ============================================================
    QWidget* buildMatches()
    {
        QWidget* page = new QWidget;
        QVBoxLayout* v = new QVBoxLayout(page);
        QHBoxLayout* h = new QHBoxLayout;
        mId = new QSpinBox; mId->setRange(FIRST_ITEM_ID, 999999); mId->setValue(FIRST_ITEM_ID);
        QPushButton* go = new QPushButton("Show best matches");
        h->addWidget(new QLabel("ID of your LOST item:")); h->addWidget(mId); h->addWidget(go); h->addStretch(1);
        v->addLayout(h);
        matchTable = makeTable({ "Rank", "Score", "ID", "Category", "Description", "Colour", "Location", "Date", "Contact" });
        v->addWidget(matchTable, 1);
        matchInfo = new QLabel("Enter the ID you were given when you reported the lost item.");
        v->addWidget(matchInfo);
        connect(go, &QPushButton::clicked, this, [this] { showMatches(); });
        return page;
    }

    void showMatches()
    {
        matchTable->setRowCount(0);
        int id = mId->value();
        int idx = findItemIndex(items, itemCount, id);
        if (idx == -1) { matchInfo->setText(QString("No item with ID %1.").arg(id)); return; }
        if (items[idx].type != TYPE_LOST) { matchInfo->setText(QString("Item %1 is a Found item. Enter a Lost item's ID.").arg(id)); return; }
        int results[MAX_ITEMS], scores[MAX_ITEMS];
        int n = findMatches(items, itemCount, items[idx], results, scores);
        if (n == 0) { matchInfo->setText("No possible matches yet. Please check again later."); return; }
        for (int i = 0; i < n; i++)
        {
            const Item& f = items[results[i]];
            addRow(matchTable, { QString::number(i + 1), QString("%1 / 100").arg(scores[i]), QString::number(f.id),
                                 q(f.category), q(f.description), q(f.colour), q(f.location), q(f.date), q(f.contact) });
        }
        matchTable->resizeColumnsToContents();
        matchInfo->setText(QString("%1 possible match(es) for item %2, best first. "
                                   "Use the Claim tab with the Found item's ID.").arg(n).arg(id));
    }

    // ============================================================
    // Claim
    // ============================================================
    QWidget* buildClaim()
    {
        QWidget* page = new QWidget;
        QVBoxLayout* v = new QVBoxLayout(page);
        QHBoxLayout* h = new QHBoxLayout;
        cId = new QSpinBox; cId->setRange(FIRST_ITEM_ID, 999999); cId->setValue(FIRST_ITEM_ID);
        QPushButton* look = new QPushButton("Look up item");
        h->addWidget(new QLabel("ID of the FOUND item:")); h->addWidget(cId); h->addWidget(look); h->addStretch(1);
        v->addLayout(h);
        cInfo = new QLabel("Look up a Found item to see its verification question.");
        cInfo->setWordWrap(true);
        cInfo->setFrameShape(QFrame::StyledPanel);
        cInfo->setMargin(8);
        v->addWidget(cInfo);
        QFormLayout* form = new QFormLayout;
        cName = new QLineEdit; cContact = new QLineEdit; cAnswer = new QLineEdit;
        form->addRow("Your name:", cName);
        form->addRow("Your contact:", cContact);
        form->addRow("Answer to the question:", cAnswer);
        v->addLayout(form);
        QPushButton* submit = new QPushButton("Submit claim");
        v->addWidget(submit, 0, Qt::AlignLeft);
        v->addStretch(1);
        connect(look, &QPushButton::clicked, this, [this] { lookUpFound(); });
        connect(submit, &QPushButton::clicked, this, [this] { submitClaim(); });
        return page;
    }

    void lookUpFound()
    {
        int idx = findItemIndex(items, itemCount, cId->value());
        if (idx == -1 || items[idx].type != TYPE_FOUND) { cInfo->setText("No Found item with that ID."); return; }
        const Item& it = items[idx];
        if (it.status != STATUS_OPEN) { cInfo->setText(QString("Item %1 is no longer available (%2).").arg(it.id).arg(q(it.status))); return; }
        cInfo->setText(QString("<b>%1</b> - %2, %3<br>Found at %4 on %5<br><br><b>Verification question:</b> %6")
                           .arg(q(it.category), q(it.description), q(it.colour), q(it.location), q(it.date),
                                it.secretQuestion.empty() ? "(none - contact " + q(it.contact) + ")" : q(it.secretQuestion)));
    }

    void submitClaim()
    {
        int newId = 0; std::string error;
        if (!submitClaimCore(items, itemCount, claims, claimCount, cId->value(),
                             s(cName->text()), s(cContact->text()), s(cAnswer->text()), newId, error))
        { QMessageBox::warning(this, "Claim not submitted", q(error)); return; }
        QMessageBox::information(this, "Claim submitted",
                                 QString("Claim #%1 submitted. Status: Pending.\nThe admin will check your answer and contact you.").arg(newId));
        cName->clear(); cContact->clear(); cAnswer->clear();
        refreshAll();
    }

    // ============================================================
    // Admin
    // ============================================================
    QWidget* buildAdmin()
    {
        adminStack = new QStackedWidget;

        // ----- page 0: login -----
        QWidget* login = new QWidget;
        QVBoxLayout* lv = new QVBoxLayout(login);
        lv->addStretch(1);
        QLabel* title = new QLabel("<h2>Admin login</h2>");
        adminPw = new QLineEdit; adminPw->setEchoMode(QLineEdit::Password); adminPw->setMaximumWidth(260);
        adminPw->setPlaceholderText("Password");
        loginBtn = new QPushButton("Log in"); loginBtn->setMaximumWidth(120);
        adminMsg = new QLabel;
        lv->addWidget(title, 0, Qt::AlignHCenter);
        lv->addWidget(adminPw, 0, Qt::AlignHCenter);
        lv->addWidget(loginBtn, 0, Qt::AlignHCenter);
        lv->addWidget(adminMsg, 0, Qt::AlignHCenter);
        lv->addStretch(2);
        connect(loginBtn, &QPushButton::clicked, this, [this] { tryLogin(); });
        connect(adminPw, &QLineEdit::returnPressed, this, [this] { tryLogin(); });
        adminStack->addWidget(login);

        // ----- page 1: panel -----
        QWidget* panel = new QWidget;
        QVBoxLayout* pv = new QVBoxLayout(panel);
        QTabWidget* sub = new QTabWidget;
        pv->addWidget(sub);
        QPushButton* logout = new QPushButton("Log out");
        pv->addWidget(logout, 0, Qt::AlignRight);
        connect(logout, &QPushButton::clicked, this, [this] {
            adminStack->setCurrentIndex(0); adminPw->clear(); adminMsg->clear(); });

        // pending claims
        QWidget* pend = new QWidget;
        QVBoxLayout* pl = new QVBoxLayout(pend);
        pendingTable = makeTable({ "Claim", "Item", "Claimant", "Contact", "Answer given", "Date" });
        pl->addWidget(pendingTable, 1);
        reviewInfo = new QLabel("Select a pending claim to review it.");
        reviewInfo->setWordWrap(true); reviewInfo->setFrameShape(QFrame::StyledPanel); reviewInfo->setMargin(8);
        pl->addWidget(reviewInfo);
        QHBoxLayout* bl = new QHBoxLayout;
        approveBtn = new QPushButton("Approve"); rejectBtn = new QPushButton("Reject");
        approveBtn->setEnabled(false); rejectBtn->setEnabled(false);
        bl->addWidget(approveBtn); bl->addWidget(rejectBtn); bl->addStretch(1);
        pl->addLayout(bl);
        sub->addTab(pend, "Pending claims");
        connect(pendingTable, &QTableWidget::itemSelectionChanged, this, [this] { updateReview(); });
        connect(approveBtn, &QPushButton::clicked, this, [this] { approveSelected(); });
        connect(rejectBtn,  &QPushButton::clicked, this, [this] { rejectSelected(); });

        // all items (admin view)
        QWidget* itemsPage = new QWidget;
        QVBoxLayout* il = new QVBoxLayout(itemsPage);
        adminItems = makeTable({ "ID", "Type", "Category", "Description", "Colour", "Location", "Date",
                                 "Status", "Contact", "Question", "Secret answer" });
        il->addWidget(adminItems, 1);
        QPushButton* ret = new QPushButton("Mark selected item as Returned");
        il->addWidget(ret, 0, Qt::AlignLeft);
        sub->addTab(itemsPage, "All items (private view)");
        connect(ret, &QPushButton::clicked, this, [this] { returnSelected(); });

        // all claims
        adminClaims = makeTable({ "Claim", "Item", "Claimant", "Contact", "Answer given", "Date", "Status" });
        sub->addTab(adminClaims, "All claims");

        // summary
        summaryText = new QPlainTextEdit; summaryText->setReadOnly(true);
        QFont mono("Consolas"); mono.setStyleHint(QFont::Monospace); summaryText->setFont(mono);
        sub->addTab(summaryText, "Summary report");

        adminStack->addWidget(panel);
        return adminStack;
    }

    void tryLogin()
    {
        if (attempts >= MAX_LOGIN_ATTEMPTS) { adminMsg->setText("Too many wrong attempts. Restart the program to try again."); return; }
        if (adminPw->text().toStdString() == ADMIN_PASSWORD)
        {
            attempts = 0; adminPw->clear(); adminMsg->clear();
            adminStack->setCurrentIndex(1);
            return;
        }
        attempts++;
        adminPw->clear();
        if (attempts >= MAX_LOGIN_ATTEMPTS)
        { adminMsg->setText("Too many wrong attempts. Admin login is locked until you restart."); loginBtn->setEnabled(false); adminPw->setEnabled(false); }
        else
            adminMsg->setText(QString("Wrong password. Attempts left: %1").arg(MAX_LOGIN_ATTEMPTS - attempts));
    }

    void updateReview()
    {
        int cid = selectedId(pendingTable);
        approveBtn->setEnabled(false); rejectBtn->setEnabled(false);
        int ci = findClaimIndex(claims, claimCount, cid);
        if (ci == -1) { reviewInfo->setText("Select a pending claim to review it."); return; }
        int ii = findItemIndex(items, itemCount, claims[ci].itemId);
        if (ii == -1) { reviewInfo->setText("The item for this claim no longer exists."); rejectBtn->setEnabled(true); return; }
        bool match = answersMatch(items[ii].secretAnswer, claims[ci].answerGiven);
        bool open  = (items[ii].status == STATUS_OPEN);
        reviewInfo->setText(QString("<b>Item %1:</b> %2 (%3), %4<br><b>Correct answer:</b> %5<br><b>Claimant said:</b> %6<br>"
                                    "<b>Result:</b> <span style='color:%7'>%8</span>")
                                .arg(items[ii].id).arg(q(items[ii].description), q(items[ii].colour), q(items[ii].location),
                                     q(items[ii].secretAnswer), q(claims[ci].answerGiven),
                                     match ? "green" : "red",
                                     match ? (open ? "ANSWER MATCHES" : "answer matches, but the item is no longer open")
                                           : "ANSWER DOES NOT MATCH - approval is blocked"));
        approveBtn->setEnabled(match && open);
        rejectBtn->setEnabled(true);
    }

    void approveSelected()
    {
        int cid = selectedId(pendingTable);
        int auto_ = 0; std::string error;
        if (!approveClaimCore(items, itemCount, claims, claimCount, cid, auto_, error))
        { QMessageBox::warning(this, "Cannot approve", q(error)); refreshAll(); return; }
        QString msg = QString("Claim #%1 approved. The item is now marked Claimed.\nHand it over, then use \"Mark selected item as Returned\".").arg(cid);
        if (auto_ > 0) msg += QString("\n%1 other pending claim(s) on the same item were rejected automatically.").arg(auto_);
        QMessageBox::information(this, "Approved", msg);
        refreshAll();
    }

    void rejectSelected()
    {
        int cid = selectedId(pendingTable);
        std::string error;
        if (!rejectClaimCore(claims, claimCount, cid, error))
        { QMessageBox::warning(this, "Cannot reject", q(error)); }
        refreshAll();
    }

    void returnSelected()
    {
        int id = selectedId(adminItems);
        if (id == -1) { QMessageBox::information(this, "Select an item", "Click an item in the table first."); return; }
        if (QMessageBox::question(this, "Mark as Returned", QString("Mark item %1 as Returned?").arg(id)) != QMessageBox::Yes) return;
        std::string error;
        if (!markReturnedCore(items, itemCount, id, error)) QMessageBox::warning(this, "Cannot mark returned", q(error));
        refreshAll();
    }

    // ============================================================
    // Refresh everything after any change
    // ============================================================
    void fillPending()
    {
        pendingTable->setRowCount(0);
        for (int i = 0; i < claimCount; i++)
            if (claims[i].status == CLAIM_PENDING)
                addRow(pendingTable, { QString::number(claims[i].id), QString::number(claims[i].itemId), q(claims[i].claimantName),
                                       q(claims[i].claimantContact), q(claims[i].answerGiven), q(claims[i].date) });
        pendingTable->resizeColumnsToContents();
        updateReview();
    }
    void fillAdminItems()
    {
        adminItems->setRowCount(0);
        for (int i = 0; i < itemCount; i++)
        {
            QStringList c = publicCells(items[i]);
            c << q(items[i].secretQuestion) << q(items[i].secretAnswer);
            addRow(adminItems, c);
        }
        adminItems->resizeColumnsToContents();
    }
    void fillAdminClaims()
    {
        adminClaims->setRowCount(0);
        for (int i = 0; i < claimCount; i++)
            addRow(adminClaims, { QString::number(claims[i].id), QString::number(claims[i].itemId), q(claims[i].claimantName),
                                  q(claims[i].claimantContact), q(claims[i].answerGiven), q(claims[i].date), q(claims[i].status) });
        adminClaims->resizeColumnsToContents();
    }
    void fillSummary()
    {
        int lost = 0, found = 0, returned = 0, open = 0, claimed = 0;
        for (int i = 0; i < itemCount; i++)
        {
            if (items[i].type == TYPE_LOST) lost++; else found++;
            if (items[i].status == STATUS_RETURNED) returned++;
            else if (items[i].status == STATUS_CLAIMED) claimed++;
            else open++;
        }
        QString t;
        t += QString("Total items reported : %1   (Lost: %2, Found: %3)\n").arg(itemCount).arg(lost).arg(found);
        t += QString("Returned             : %1\n").arg(returned);
        t += QString("Still pending        : %1   (Open: %2, Claimed awaiting pickup: %3)\n\n").arg(open + claimed).arg(open).arg(claimed);
        t += QString("%1 %2 %3 %4\n").arg("Category", -26).arg("Reported", 9).arg("Returned", 9).arg("Pending", 8);
        t += QString(55, '-') + "\n";
        for (int c = 0; c < NUM_CATEGORIES; c++)
        {
            int rep = 0, ret = 0;
            for (int i = 0; i < itemCount; i++)
                if (items[i].category == CATEGORY_LIST[c]) { rep++; if (items[i].status == STATUS_RETURNED) ret++; }
            t += QString("%1 %2 %3 %4\n").arg(CATEGORY_LIST[c], -26).arg(rep, 9).arg(ret, 9).arg(rep - ret, 8);
        }
        int cp = 0, ca = 0, cr = 0;
        for (int i = 0; i < claimCount; i++)
        {
            if (claims[i].status == CLAIM_PENDING) cp++;
            else if (claims[i].status == CLAIM_APPROVED) ca++;
            else cr++;
        }
        t += QString("\nClaims: %1 total  (Pending: %2, Approved: %3, Rejected: %4)\n").arg(claimCount).arg(cp).arg(ca).arg(cr);
        summaryText->setPlainText(t);
    }

    void refreshAll()
    {
        runSearch();
        fillPending();
        fillAdminItems();
        fillAdminClaims();
        fillSummary();
        statusBar()->showMessage(QString("%1 item(s), %2 claim(s) loaded").arg(itemCount).arg(claimCount));
    }
};

int main(int argc, char* argv[])
{
    std::error_code ec;
    std::filesystem::create_directories("data", ec);
    loadItems(items, itemCount);
    loadClaims(claims, claimCount);

    QApplication app(argc, argv);
    app.setStyle("Fusion");
    app.setStyleSheet("QPushButton { padding: 6px 16px; } QTabBar::tab { padding: 8px 16px; }");
    MainWindow w;
#ifdef GUI_SCREENSHOT
    w.screenshotAll("/tmp/shot_");
    return 0;
#endif
    w.show();
    return app.exec();
}
