#pragma once

#include <QMainWindow>
#include <QSerialPort>
#include <QSqlDatabase>

class QComboBox;
class QPushButton;
class QLabel;
class QLineEdit;
class QTableWidget;
class QTimer;

class MainWindow : public QMainWindow
{
    Q_OBJECT

public:
    explicit MainWindow(QWidget *parent = nullptr);
    ~MainWindow() override;

private slots:
    // الاتصال
    void refreshPorts();
    void toggleConnection();
    void onReadyRead();
    void onSerialError(QSerialPort::SerialPortError err);

    // الطلاب
    void saveStudent();
    void deleteStudent();
    void clearForm();
    void scanForForm();
    void fillFormFromRow(int row);

    // الحضور
    void exportCsv();

private:
    void initDatabase();
    void buildUi();
    QWidget *buildAttendanceTab();
    QWidget *buildStudentsTab();
    QTableWidget *makeTable(const QStringList &headers);

    void handleLine(const QString &line);
    void handleUid(const QString &uid);
    void sendCommand(const QString &cmd);

    void loadStudents();
    void loadAttendance();
    void setBanner(const QString &text, const QString &color);
    void showStudent(const QString &name, const QString &code, const QString &dept,
                     const QString &level, const QString &uid, const QString &time);
    void clearCard();
    void setConnectionState(bool connected);

    // UI
    QLabel *clockLabel = nullptr;
    QComboBox *portCombo = nullptr;
    QPushButton *connectBtn = nullptr;
    QLabel *connLabel = nullptr;

    QLabel *banner = nullptr;
    QLabel *avatar = nullptr;
    QLabel *nameLbl = nullptr;
    QLabel *codeLbl = nullptr;
    QLabel *deptLbl = nullptr;
    QLabel *levelLbl = nullptr;
    QLabel *uidLbl = nullptr;
    QLabel *timeLbl = nullptr;
    QLabel *countLbl = nullptr;
    QTableWidget *attTable = nullptr;

    QLineEdit *uidEdit = nullptr;
    QLineEdit *codeEdit = nullptr;
    QLineEdit *nameEdit = nullptr;
    QLineEdit *deptEdit = nullptr;
    QLineEdit *levelEdit = nullptr;
    QLabel *formHint = nullptr;
    QTableWidget *stuTable = nullptr;

    // الحالة
    QSerialPort serial;
    QByteArray rxBuffer;
    QSqlDatabase db;
    bool waitingForFormScan = false;
    QTimer *clockTimer = nullptr;
};
