#include "mainwindow.h"

#include <QComboBox>
#include <QDateTime>
#include <QDir>
#include <QFile>
#include <QFileDialog>
#include <QFrame>
#include <QGridLayout>
#include <QGroupBox>
#include <QHBoxLayout>
#include <QHeaderView>
#include <QLabel>
#include <QLineEdit>
#include <QMessageBox>
#include <QPushButton>
#include <QSerialPortInfo>
#include <QSqlError>
#include <QSqlQuery>
#include <QStandardPaths>
#include <QTabWidget>
#include <QTableWidget>
#include <QTextStream>
#include <QTimer>
#include <QVBoxLayout>

namespace {

const QString kPurple = QStringLiteral("#6A4A9C");
const QString kGreen  = QStringLiteral("#2E9E5B");
const QString kRed    = QStringLiteral("#C0392B");
const QString kOrange = QStringLiteral("#E08A1E");
const QString kGray   = QStringLiteral("#8A8A99");

// يحوّل أي شكل للـ UID إلى الشكل DE:AD:BE:EF
QString normalizeUid(const QString &raw)
{
    QString hex;
    for (const QChar &c : raw) {
        const QChar u = c.toUpper();
        if (u.isDigit() || (u >= QChar('A') && u <= QChar('F')))
            hex += u;
    }
    QStringList parts;
    for (int i = 0; i + 1 < hex.size(); i += 2)
        parts << hex.mid(i, 2);
    return parts.join(':');
}

QString latin(const QDateTime &dt, const QString &fmt)
{
    return QLocale::c().toString(dt, fmt);
}

} // namespace

// =====================================================================
MainWindow::MainWindow(QWidget *parent) : QMainWindow(parent)
{
    setWindowTitle(QStringLiteral("نظام الحضور - Innovation University"));
    setWindowIcon(QIcon(":/resources/logo.png"));

    initDatabase();
    buildUi();

    connect(&serial, &QSerialPort::readyRead, this, &MainWindow::onReadyRead);
    connect(&serial, &QSerialPort::errorOccurred, this, &MainWindow::onSerialError);

    clockTimer = new QTimer(this);
    connect(clockTimer, &QTimer::timeout, this, [this] {
        clockLabel->setText(latin(QDateTime::currentDateTime(), "dd/MM/yyyy   HH:mm:ss"));
    });
    clockTimer->start(1000);
    clockLabel->setText(latin(QDateTime::currentDateTime(), "dd/MM/yyyy   HH:mm:ss"));

    refreshPorts();
    loadStudents();
    loadAttendance();
    clearCard();
}

MainWindow::~MainWindow()
{
    if (serial.isOpen())
        serial.close();
}

// =====================================================================
// قاعدة البيانات
// =====================================================================
void MainWindow::initDatabase()
{
    const QString dir = QStandardPaths::writableLocation(QStandardPaths::AppDataLocation);
    QDir().mkpath(dir);

    db = QSqlDatabase::addDatabase("QSQLITE");
    db.setDatabaseName(dir + "/attendance.db");
    if (!db.open()) {
        QMessageBox::critical(nullptr, QStringLiteral("خطأ"),
                              QStringLiteral("تعذر فتح قاعدة البيانات:\n") + db.lastError().text());
        return;
    }

    QSqlQuery q(db);
    q.exec("PRAGMA foreign_keys = ON");
    q.exec("CREATE TABLE IF NOT EXISTS students ("
           " id INTEGER PRIMARY KEY AUTOINCREMENT,"
           " uid TEXT NOT NULL UNIQUE,"
           " code TEXT NOT NULL UNIQUE,"
           " name TEXT NOT NULL,"
           " department TEXT,"
           " level TEXT)");
    q.exec("CREATE TABLE IF NOT EXISTS attendance ("
           " id INTEGER PRIMARY KEY AUTOINCREMENT,"
           " student_id INTEGER NOT NULL REFERENCES students(id) ON DELETE CASCADE,"
           " date TEXT NOT NULL,"
           " time TEXT NOT NULL,"
           " UNIQUE(student_id, date))");
}

// =====================================================================
// الواجهة
// =====================================================================
QTableWidget *MainWindow::makeTable(const QStringList &headers)
{
    auto *t = new QTableWidget(0, headers.size());
    t->setHorizontalHeaderLabels(headers);
    t->setEditTriggers(QAbstractItemView::NoEditTriggers);
    t->setSelectionBehavior(QAbstractItemView::SelectRows);
    t->setSelectionMode(QAbstractItemView::SingleSelection);
    t->setAlternatingRowColors(true);
    t->verticalHeader()->setVisible(false);
    t->horizontalHeader()->setStretchLastSection(true);
    t->horizontalHeader()->setSectionResizeMode(QHeaderView::Interactive);
    return t;
}

void MainWindow::buildUi()
{
    setStyleSheet(QStringLiteral(
        "QMainWindow, QWidget#root { background:#F4F1F9; }"
        "QFrame#header { background:white; border-bottom:3px solid %1; }"
        "QFrame#card, QFrame#bar { background:white; border:1px solid #DDD6EA; border-radius:10px; }"
        "QPushButton { background:%1; color:white; border:none; border-radius:6px; padding:7px 18px; }"
        "QPushButton:hover { background:#7B5BAE; }"
        "QPushButton:disabled { background:#B9B3C4; }"
        "QPushButton#danger { background:%2; }"
        "QPushButton#secondary { background:#EDE7F6; color:%1; border:1px solid %1; }"
        "QLineEdit, QComboBox { background:white; border:1px solid #CFC6E0; border-radius:5px; padding:6px; }"
        "QHeaderView::section { background:%1; color:white; padding:6px; border:none; }"
        "QTableWidget { background:white; alternate-background-color:#F7F4FB; gridline-color:#EEE9F6; }"
        "QTabBar::tab { padding:9px 26px; background:#E6DFF2; border-top-left-radius:6px; border-top-right-radius:6px; }"
        "QTabBar::tab:selected { background:%1; color:white; }"
        "QTabWidget::pane { border:1px solid #DDD6EA; background:#F4F1F9; }")
        .arg(kPurple, kRed));

    auto *root = new QWidget;
    root->setObjectName("root");
    auto *vbox = new QVBoxLayout(root);
    vbox->setContentsMargins(0, 0, 0, 0);
    vbox->setSpacing(10);

    // ---------- الهيدر ----------
    auto *header = new QFrame;
    header->setObjectName("header");
    auto *hl = new QHBoxLayout(header);
    hl->setContentsMargins(20, 8, 20, 8);

    auto *logo = new QLabel;
    QPixmap pm(":/resources/logo.png");
    logo->setPixmap(pm.scaledToHeight(60, Qt::SmoothTransformation));
    hl->addWidget(logo);

    auto *title = new QLabel(QStringLiteral("نظام تسجيل الحضور بالكروت"));
    title->setStyleSheet(QStringLiteral("font-size:22px; font-weight:bold; color:%1;").arg(kPurple));
    hl->addSpacing(20);
    hl->addWidget(title);
    hl->addStretch();

    clockLabel = new QLabel;
    clockLabel->setStyleSheet(QStringLiteral("font-size:18px; color:%1;").arg(kPurple));
    hl->addWidget(clockLabel);
    vbox->addWidget(header);

    // ---------- شريط الاتصال ----------
    auto *bar = new QFrame;
    bar->setObjectName("bar");
    auto *bl = new QHBoxLayout(bar);
    bl->addWidget(new QLabel(QStringLiteral("المنفذ (COM):")));
    portCombo = new QComboBox;
    portCombo->setMinimumWidth(260);
    bl->addWidget(portCombo);

    auto *refreshBtn = new QPushButton(QStringLiteral("تحديث"));
    refreshBtn->setObjectName("secondary");
    connect(refreshBtn, &QPushButton::clicked, this, &MainWindow::refreshPorts);
    bl->addWidget(refreshBtn);

    connectBtn = new QPushButton(QStringLiteral("اتصال"));
    connect(connectBtn, &QPushButton::clicked, this, &MainWindow::toggleConnection);
    bl->addWidget(connectBtn);

    connLabel = new QLabel;
    bl->addSpacing(15);
    bl->addWidget(connLabel);
    bl->addStretch();
    setConnectionState(false);

    auto *barWrap = new QHBoxLayout;
    barWrap->setContentsMargins(15, 0, 15, 0);
    barWrap->addWidget(bar);
    vbox->addLayout(barWrap);

    // ---------- التابات ----------
    auto *tabs = new QTabWidget;
    tabs->addTab(buildAttendanceTab(), QStringLiteral("الحضور"));
    tabs->addTab(buildStudentsTab(), QStringLiteral("الطلاب"));

    auto *tabWrap = new QHBoxLayout;
    tabWrap->setContentsMargins(15, 0, 15, 15);
    tabWrap->addWidget(tabs);
    vbox->addLayout(tabWrap, 1);

    setCentralWidget(root);
}

QWidget *MainWindow::buildAttendanceTab()
{
    auto *page = new QWidget;
    auto *hl = new QHBoxLayout(page);
    hl->setContentsMargins(12, 12, 12, 12);
    hl->setSpacing(14);

    // ----- كارت الطالب -----
    auto *card = new QFrame;
    card->setObjectName("card");
    card->setFixedWidth(430);
    auto *cl = new QVBoxLayout(card);
    cl->setContentsMargins(20, 20, 20, 20);
    cl->setSpacing(10);

    banner = new QLabel;
    banner->setAlignment(Qt::AlignCenter);
    banner->setWordWrap(true);
    banner->setMinimumHeight(70);
    cl->addWidget(banner);

    avatar = new QLabel;
    avatar->setFixedSize(110, 110);
    avatar->setAlignment(Qt::AlignCenter);
    cl->addWidget(avatar, 0, Qt::AlignHCenter);

    nameLbl = new QLabel;
    nameLbl->setAlignment(Qt::AlignCenter);
    nameLbl->setWordWrap(true);
    nameLbl->setStyleSheet("font-size:22px; font-weight:bold;");
    cl->addWidget(nameLbl);

    auto *grid = new QGridLayout;
    grid->setHorizontalSpacing(12);
    grid->setVerticalSpacing(8);
    auto addRow = [&](int r, const QString &label, QLabel *&value) {
        auto *k = new QLabel(label);
        k->setStyleSheet(QStringLiteral("color:%1; font-weight:bold;").arg(kPurple));
        value = new QLabel;
        value->setTextInteractionFlags(Qt::TextSelectableByMouse);
        grid->addWidget(k, r, 0);
        grid->addWidget(value, r, 1);
    };
    addRow(0, QStringLiteral("الكود الجامعي:"), codeLbl);
    addRow(1, QStringLiteral("القسم:"), deptLbl);
    addRow(2, QStringLiteral("الفرقة:"), levelLbl);
    addRow(3, QStringLiteral("وقت التسجيل:"), timeLbl);
    addRow(4, QStringLiteral("رقم الكارت:"), uidLbl);
    grid->setColumnStretch(1, 1);
    cl->addLayout(grid);
    cl->addStretch();
    hl->addWidget(card);

    // ----- جدول حضور اليوم -----
    auto *right = new QVBoxLayout;
    auto *top = new QHBoxLayout;
    auto *t = new QLabel(QStringLiteral("حضور اليوم"));
    t->setStyleSheet(QStringLiteral("font-size:18px; font-weight:bold; color:%1;").arg(kPurple));
    top->addWidget(t);
    countLbl = new QLabel;
    countLbl->setStyleSheet(QStringLiteral("background:%1; color:white; border-radius:10px; padding:3px 12px;").arg(kPurple));
    top->addWidget(countLbl);
    top->addStretch();
    auto *exportBtn = new QPushButton(QStringLiteral("تصدير الحضور (CSV)"));
    connect(exportBtn, &QPushButton::clicked, this, &MainWindow::exportCsv);
    top->addWidget(exportBtn);
    right->addLayout(top);

    attTable = makeTable({QStringLiteral("الوقت"), QStringLiteral("الكود"), QStringLiteral("الاسم"),
                          QStringLiteral("القسم"), QStringLiteral("الفرقة")});
    right->addWidget(attTable, 1);
    hl->addLayout(right, 1);

    return page;
}

QWidget *MainWindow::buildStudentsTab()
{
    auto *page = new QWidget;
    auto *hl = new QHBoxLayout(page);
    hl->setContentsMargins(12, 12, 12, 12);
    hl->setSpacing(14);

    // ----- الفورم -----
    auto *card = new QFrame;
    card->setObjectName("card");
    card->setFixedWidth(430);
    auto *cl = new QVBoxLayout(card);
    cl->setContentsMargins(20, 20, 20, 20);
    cl->setSpacing(8);

    auto *t = new QLabel(QStringLiteral("بيانات الطالب"));
    t->setStyleSheet(QStringLiteral("font-size:18px; font-weight:bold; color:%1;").arg(kPurple));
    cl->addWidget(t);

    auto addField = [&](const QString &label, QLineEdit *&edit) {
        cl->addWidget(new QLabel(label));
        edit = new QLineEdit;
        cl->addWidget(edit);
    };

    cl->addWidget(new QLabel(QStringLiteral("رقم الكارت (UID)")));
    auto *uidRow = new QHBoxLayout;
    uidEdit = new QLineEdit;
    uidEdit->setPlaceholderText("DE:AD:BE:EF");
    uidEdit->setLayoutDirection(Qt::LeftToRight);
    uidRow->addWidget(uidEdit, 1);
    auto *scanBtn = new QPushButton(QStringLiteral("اقرأ من الكارت"));
    scanBtn->setObjectName("secondary");
    connect(scanBtn, &QPushButton::clicked, this, &MainWindow::scanForForm);
    uidRow->addWidget(scanBtn);
    cl->addLayout(uidRow);

    addField(QStringLiteral("الكود الجامعي"), codeEdit);
    addField(QStringLiteral("الاسم"), nameEdit);
    addField(QStringLiteral("القسم"), deptEdit);
    addField(QStringLiteral("الفرقة"), levelEdit);

    formHint = new QLabel;
    formHint->setWordWrap(true);
    formHint->setStyleSheet(QStringLiteral("color:%1;").arg(kOrange));
    cl->addWidget(formHint);

    auto *btns = new QHBoxLayout;
    auto *saveBtn = new QPushButton(QStringLiteral("حفظ"));
    connect(saveBtn, &QPushButton::clicked, this, &MainWindow::saveStudent);
    auto *clearBtn = new QPushButton(QStringLiteral("جديد"));
    clearBtn->setObjectName("secondary");
    connect(clearBtn, &QPushButton::clicked, this, &MainWindow::clearForm);
    auto *delBtn = new QPushButton(QStringLiteral("حذف"));
    delBtn->setObjectName("danger");
    connect(delBtn, &QPushButton::clicked, this, &MainWindow::deleteStudent);
    btns->addWidget(saveBtn);
    btns->addWidget(clearBtn);
    btns->addWidget(delBtn);
    cl->addLayout(btns);
    cl->addStretch();
    hl->addWidget(card);

    // ----- جدول الطلاب -----
    stuTable = makeTable({QStringLiteral("الكود"), QStringLiteral("الاسم"), QStringLiteral("القسم"),
                          QStringLiteral("الفرقة"), QStringLiteral("رقم الكارت")});
    connect(stuTable, &QTableWidget::cellClicked, this, [this](int row, int) { fillFormFromRow(row); });
    hl->addWidget(stuTable, 1);

    return page;
}

// =====================================================================
// الاتصال
// =====================================================================
void MainWindow::refreshPorts()
{
    const QString current = portCombo->currentData().toString();
    portCombo->clear();
    for (const QSerialPortInfo &info : QSerialPortInfo::availablePorts()) {
        QString text = info.portName();
        if (!info.description().isEmpty())
            text += " - " + info.description();
        portCombo->addItem(text, info.portName());
    }
    const int idx = portCombo->findData(current);
    if (idx >= 0)
        portCombo->setCurrentIndex(idx);
}

void MainWindow::setConnectionState(bool connected)
{
    connectBtn->setText(connected ? QStringLiteral("قطع الاتصال") : QStringLiteral("اتصال"));
    portCombo->setEnabled(!connected);
    connLabel->setText(connected ? QStringLiteral("● متصل") : QStringLiteral("● غير متصل"));
    connLabel->setStyleSheet(QStringLiteral("font-weight:bold; color:%1;").arg(connected ? kGreen : kRed));
}

void MainWindow::toggleConnection()
{
    if (serial.isOpen()) {
        serial.close();
        setConnectionState(false);
        return;
    }

    const QString name = portCombo->currentData().toString();
    if (name.isEmpty()) {
        QMessageBox::warning(this, QStringLiteral("تنبيه"), QStringLiteral("اختار المنفذ الأول."));
        return;
    }

    serial.setPortName(name);
    serial.setBaudRate(QSerialPort::Baud115200);
    serial.setDataBits(QSerialPort::Data8);
    serial.setParity(QSerialPort::NoParity);
    serial.setStopBits(QSerialPort::OneStop);
    serial.setFlowControl(QSerialPort::NoFlowControl);

    if (!serial.open(QIODevice::ReadWrite)) {
        QMessageBox::critical(this, QStringLiteral("فشل الاتصال"),
                              QStringLiteral("تعذر فتح %1:\n%2\n\nتأكد إن Serial Monitor في Arduino IDE مقفول.")
                                  .arg(name, serial.errorString()));
        return;
    }
    rxBuffer.clear();
    setConnectionState(true);

    // فعّل وضع التطبيق في الـ ESP32 (بعد لحظة، لأن USB ممكن يعمل Reset للبورد)
    QTimer::singleShot(1500, this, [this] { sendCommand("APP"); });
}

void MainWindow::onSerialError(QSerialPort::SerialPortError err)
{
    if (err == QSerialPort::ResourceError || err == QSerialPort::DeviceNotFoundError) {
        serial.close();
        setConnectionState(false);
        setBanner(QStringLiteral("انقطع الاتصال بالجهاز"), kRed);
    }
}

void MainWindow::sendCommand(const QString &cmd)
{
    if (serial.isOpen())
        serial.write((cmd + "\n").toUtf8());
}

void MainWindow::onReadyRead()
{
    rxBuffer += serial.readAll();
    int nl;
    while ((nl = rxBuffer.indexOf('\n')) >= 0) {
        const QString line = QString::fromUtf8(rxBuffer.left(nl)).trimmed();
        rxBuffer.remove(0, nl + 1);
        if (!line.isEmpty())
            handleLine(line);
    }
}

void MainWindow::handleLine(const QString &line)
{
    // الصيغ المدعومة:  CARD:DE:AD:BE:EF   أو   CARD:DE:AD:BE:EF:GRANTED / :DENIED
    if (!line.startsWith("CARD:"))
        return;

    QString uid = line.mid(5);
    if (uid.endsWith(":GRANTED"))
        uid.chop(8);
    else if (uid.endsWith(":DENIED"))
        uid.chop(7);

    uid = normalizeUid(uid);
    if (!uid.isEmpty())
        handleUid(uid);
}

// =====================================================================
// منطق الحضور
// =====================================================================
void MainWindow::handleUid(const QString &uid)
{
    // وضع "اقرأ من الكارت" في صفحة الطلاب
    if (waitingForFormScan) {
        waitingForFormScan = false;
        uidEdit->setText(uid);
        formHint->setText(QStringLiteral("تم قراءة الكارت. كمّل باقي البيانات واضغط حفظ."));
        sendCommand("OPEN");
        return;
    }

    QSqlQuery q(db);
    q.prepare("SELECT id, code, name, department, level FROM students WHERE uid = ?");
    q.addBindValue(uid);
    q.exec();

    if (!q.next()) {
        clearCard();
        uidLbl->setText(uid);
        setBanner(QStringLiteral("كارت غير مسجل في النظام"), kRed);
        sendCommand("DENY");
        return;
    }

    const int id = q.value(0).toInt();
    const QString code = q.value(1).toString();
    const QString name = q.value(2).toString();
    const QString dept = q.value(3).toString();
    const QString level = q.value(4).toString();

    const QDateTime now = QDateTime::currentDateTime();
    const QString date = latin(now, "yyyy-MM-dd");
    const QString time = latin(now, "HH:mm:ss");

    // هل اتسجل النهارده؟
    QSqlQuery chk(db);
    chk.prepare("SELECT time FROM attendance WHERE student_id = ? AND date = ?");
    chk.addBindValue(id);
    chk.addBindValue(date);
    chk.exec();

    if (chk.next()) {
        showStudent(name, code, dept, level, uid, chk.value(0).toString());
        setBanner(QStringLiteral("تم تسجيل الحضور مسبقًا اليوم"), kOrange);
        sendCommand("OPEN");
        return;
    }

    QSqlQuery ins(db);
    ins.prepare("INSERT INTO attendance(student_id, date, time) VALUES(?,?,?)");
    ins.addBindValue(id);
    ins.addBindValue(date);
    ins.addBindValue(time);
    if (!ins.exec()) {
        setBanner(QStringLiteral("خطأ في حفظ الحضور: ") + ins.lastError().text(), kRed);
        sendCommand("DENY");
        return;
    }

    showStudent(name, code, dept, level, uid, time);
    setBanner(QStringLiteral("✔ تم تسجيل الحضور"), kGreen);
    sendCommand("OPEN");
    loadAttendance();
}

void MainWindow::setBanner(const QString &text, const QString &color)
{
    banner->setText(text);
    banner->setStyleSheet(QStringLiteral(
        "background:%1; color:white; font-size:20px; font-weight:bold; border-radius:8px; padding:8px;").arg(color));
}

void MainWindow::showStudent(const QString &name, const QString &code, const QString &dept,
                             const QString &level, const QString &uid, const QString &time)
{
    nameLbl->setText(name);
    codeLbl->setText(code);
    deptLbl->setText(dept);
    levelLbl->setText(level);
    uidLbl->setText(uid);
    timeLbl->setText(time);
    avatar->setText(name.left(1));
    avatar->setStyleSheet(QStringLiteral(
        "background:%1; color:white; font-size:48px; font-weight:bold; border-radius:55px;").arg(kPurple));
}

void MainWindow::clearCard()
{
    setBanner(QStringLiteral("قرّب الكارت من القارئ"), kGray);
    nameLbl->setText(QStringLiteral("—"));
    codeLbl->clear();
    deptLbl->clear();
    levelLbl->clear();
    uidLbl->clear();
    timeLbl->clear();
    avatar->setText("?");
    avatar->setStyleSheet(QStringLiteral(
        "background:#D9D3E6; color:white; font-size:48px; font-weight:bold; border-radius:55px;"));
}

void MainWindow::loadAttendance()
{
    QSqlQuery q(db);
    q.prepare("SELECT a.time, s.code, s.name, s.department, s.level "
              "FROM attendance a JOIN students s ON s.id = a.student_id "
              "WHERE a.date = ? ORDER BY a.id DESC");
    q.addBindValue(latin(QDateTime::currentDateTime(), "yyyy-MM-dd"));
    q.exec();

    attTable->setRowCount(0);
    while (q.next()) {
        const int r = attTable->rowCount();
        attTable->insertRow(r);
        for (int c = 0; c < 5; ++c)
            attTable->setItem(r, c, new QTableWidgetItem(q.value(c).toString()));
    }
    attTable->resizeColumnsToContents();
    countLbl->setText(QStringLiteral("العدد: %1").arg(attTable->rowCount()));
}

// =====================================================================
// الطلاب
// =====================================================================
void MainWindow::loadStudents()
{
    QSqlQuery q(db);
    q.exec("SELECT id, code, name, department, level, uid FROM students ORDER BY name");

    stuTable->setRowCount(0);
    while (q.next()) {
        const int r = stuTable->rowCount();
        stuTable->insertRow(r);
        for (int c = 0; c < 5; ++c)
            stuTable->setItem(r, c, new QTableWidgetItem(q.value(c + 1).toString()));
        stuTable->item(r, 0)->setData(Qt::UserRole, q.value(0).toInt());
    }
    stuTable->resizeColumnsToContents();
}

void MainWindow::fillFormFromRow(int row)
{
    codeEdit->setText(stuTable->item(row, 0)->text());
    nameEdit->setText(stuTable->item(row, 1)->text());
    deptEdit->setText(stuTable->item(row, 2)->text());
    levelEdit->setText(stuTable->item(row, 3)->text());
    uidEdit->setText(stuTable->item(row, 4)->text());
    formHint->clear();
}

void MainWindow::clearForm()
{
    uidEdit->clear();
    codeEdit->clear();
    nameEdit->clear();
    deptEdit->clear();
    levelEdit->clear();
    formHint->clear();
    waitingForFormScan = false;
    stuTable->clearSelection();
}

void MainWindow::scanForForm()
{
    if (!serial.isOpen()) {
        QMessageBox::information(this, QStringLiteral("تنبيه"), QStringLiteral("اتصل بالجهاز الأول."));
        return;
    }
    waitingForFormScan = true;
    formHint->setText(QStringLiteral("قرّب الكارت من القارئ الآن..."));
}

void MainWindow::saveStudent()
{
    const QString uid = normalizeUid(uidEdit->text());
    const QString code = codeEdit->text().trimmed();
    const QString name = nameEdit->text().trimmed();

    if (uid.isEmpty() || code.isEmpty() || name.isEmpty()) {
        QMessageBox::warning(this, QStringLiteral("بيانات ناقصة"),
                             QStringLiteral("رقم الكارت والكود والاسم مطلوبين."));
        return;
    }

    // لو الكود موجود نعدّله، غير كده نضيف جديد
    QSqlQuery find(db);
    find.prepare("SELECT id FROM students WHERE code = ?");
    find.addBindValue(code);
    find.exec();

    QSqlQuery q(db);
    if (find.next()) {
        q.prepare("UPDATE students SET uid=?, name=?, department=?, level=? WHERE id=?");
        q.addBindValue(uid);
        q.addBindValue(name);
        q.addBindValue(deptEdit->text().trimmed());
        q.addBindValue(levelEdit->text().trimmed());
        q.addBindValue(find.value(0).toInt());
    } else {
        q.prepare("INSERT INTO students(uid, code, name, department, level) VALUES(?,?,?,?,?)");
        q.addBindValue(uid);
        q.addBindValue(code);
        q.addBindValue(name);
        q.addBindValue(deptEdit->text().trimmed());
        q.addBindValue(levelEdit->text().trimmed());
    }

    if (!q.exec()) {
        QMessageBox::critical(this, QStringLiteral("خطأ"),
                              QStringLiteral("تعذر الحفظ. غالبًا الكارت أو الكود مستخدم لطالب تاني.\n")
                                  + q.lastError().text());
        return;
    }

    loadStudents();
    loadAttendance();
    clearForm();
    formHint->setStyleSheet(QStringLiteral("color:%1;").arg(kGreen));
    formHint->setText(QStringLiteral("تم الحفظ."));
}

void MainWindow::deleteStudent()
{
    const QString code = codeEdit->text().trimmed();
    if (code.isEmpty())
        return;

    if (QMessageBox::question(this, QStringLiteral("تأكيد الحذف"),
                              QStringLiteral("هيتم حذف الطالب وكل سجلات حضوره. متأكد؟")) != QMessageBox::Yes)
        return;

    QSqlQuery q(db);
    q.exec("PRAGMA foreign_keys = ON");
    q.prepare("DELETE FROM students WHERE code = ?");
    q.addBindValue(code);
    q.exec();

    loadStudents();
    loadAttendance();
    clearForm();
}

// =====================================================================
// التصدير
// =====================================================================
void MainWindow::exportCsv()
{
    const QString path = QFileDialog::getSaveFileName(
        this, QStringLiteral("تصدير الحضور"),
        QDir::homePath() + "/attendance_" + latin(QDateTime::currentDateTime(), "yyyyMMdd") + ".csv",
        "CSV (*.csv)");
    if (path.isEmpty())
        return;

    QFile f(path);
    if (!f.open(QIODevice::WriteOnly | QIODevice::Text)) {
        QMessageBox::critical(this, QStringLiteral("خطأ"), QStringLiteral("تعذر إنشاء الملف."));
        return;
    }

    f.write("\xEF\xBB\xBF"); // BOM عشان Excel يقرأ العربي صح
    QTextStream out(&f);
    out.setEncoding(QStringConverter::Utf8);
    out << QStringLiteral("التاريخ,الوقت,الكود,الاسم,القسم,الفرقة\n");

    auto esc = [](QString s) { s.replace('"', "\"\""); return '"' + s + '"'; };

    QSqlQuery q(db);
    q.exec("SELECT a.date, a.time, s.code, s.name, s.department, s.level "
           "FROM attendance a JOIN students s ON s.id = a.student_id "
           "ORDER BY a.date DESC, a.time DESC");
    while (q.next()) {
        QStringList cols;
        for (int i = 0; i < 6; ++i)
            cols << esc(q.value(i).toString());
        out << cols.join(',') << "\n";
    }

    QMessageBox::information(this, QStringLiteral("تم"), QStringLiteral("تم التصدير بنجاح."));
}
