#ifndef EMBEDDED_TOOL_MAINWINDOW_H
#define EMBEDDED_TOOL_MAINWINDOW_H

#include <QHash>
#include <QMainWindow>

class AlgorithmPage;
class QListWidget;
class QStackedWidget;

class MainWindow : public QMainWindow
{
    Q_OBJECT

public:
    explicit MainWindow(QWidget *parent = nullptr);
    ~MainWindow() override;

    void showPage(const QString &id);
    class AlgorithmPage *page(const QString &id) const;

protected:
    void closeEvent(QCloseEvent *event) override;

private:
    void buildUi();
    void buildMenu();
    QWidget *buildSidebar();
    QWidget *buildStartPage();
    void showHelp();
    void showAbout();

    QListWidget *nav_ = nullptr;
    QStackedWidget *stack_ = nullptr;
    QWidget *sidebar_ = nullptr;
    QHash<QString, int> pageIndex_;
};

#endif // EMBEDDED_TOOL_MAINWINDOW_H
