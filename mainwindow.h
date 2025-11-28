#ifndef MAINWINDOW_H
#define MAINWINDOW_H

#include <QMainWindow>
#include <QVector>

QT_BEGIN_NAMESPACE
namespace Ui { class MainWindow; }
QT_END_NAMESPACE

class MainWindow : public QMainWindow
{
    Q_OBJECT

public:
    explicit MainWindow(QWidget *parent = nullptr);
    ~MainWindow();

private slots:
    void on_pushButton_clicked();
    void on_pushbutton_clicked();
    void on_compute_clicked();

private:
    Ui::MainWindow *ui;

    QVector<double> tData;
    QVector<double> xData;
    QVector<double> yData;
    QVector<double> batData;

    bool loadFile(const QString &fileName);
    double interpolate(double t,
                       const QVector<double> &tVec,
                       const QVector<double> &yVec) const;
    int indexOfNearest(double value,
                       const QVector<double> &vec) const;
    double integrateBattery(double tMin, double tMax) const;
    void plotAll();
};

#endif // MAINWINDOW_H
