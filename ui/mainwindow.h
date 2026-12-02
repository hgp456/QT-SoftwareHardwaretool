#ifndef EMBEDDED_TOOL_MAINWINDOW_H
#define EMBEDDED_TOOL_MAINWINDOW_H

#include <QHash>
#include <QMainWindow>
#include <QVector>

class AlgorithmPage;
class QGridLayout;
class QListWidget;
class QResizeEvent;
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
    void resizeEvent(QResizeEvent *event) override;

private:
    void buildUi();
    void buildMenu();
    QWidget *buildSidebar();
    QWidget *buildStartPage();
    void showHelp();
    void showAbout();
    void relayoutStartCards();

    QListWidget *nav_ = nullptr;
    QStackedWidget *stack_ = nullptr;
    QWidget *sidebar_ = nullptr;
    QHash<QString, int> pageIndex_;
    QGridLayout *cardsGrid_ = nullptr;
    QVector<QWidget *> cards_;
};

#endif // EMBEDDED_TOOL_MAINWINDOW_H
