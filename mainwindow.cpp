#include "mainwindow.h"
#include "ui_mainwindow.h"
#include "qcustomplot.h"

#include <QFileDialog>
#include <QFile>
#include <QMessageBox>
#include <algorithm>
#include <cmath>

MainWindow::MainWindow(QWidget *parent)
    : QMainWindow(parent)
    , ui(new Ui::MainWindow)
{
    ui->setupUi(this);

    ui->customPlot->setInteractions(QCP::iRangeDrag | QCP::iRangeZoom);
    ui->customPlot_2->setInteractions(QCP::iRangeDrag | QCP::iRangeZoom);
    ui->customPlot_3->setInteractions(QCP::iRangeDrag | QCP::iRangeZoom);

    ui->customPlot->xAxis->setLabel("t (s)");
    ui->customPlot->yAxis->setLabel("x(t)");
    ui->customPlot_2->xAxis->setLabel("t (s)");
    ui->customPlot_2->yAxis->setLabel("y(t)");
    ui->customPlot_3->xAxis->setLabel("t (s)");
    ui->customPlot_3->yAxis->setLabel("bat(t)");
}

MainWindow::~MainWindow()
{
    delete ui;
}

bool MainWindow::loadFile(const QString &fileName)
{
    QFile f(fileName);
    if (!f.open(QIODevice::ReadOnly))
        return false;

    tData.clear();
    xData.clear();
    yData.clear();
    batData.clear();

    struct Registro
    {
        float x;
        float y;
        float t;
        float bat;
    } reg;

    while (true) {
        qint64 n = f.read(reinterpret_cast<char*>(&reg), sizeof(reg));
        if (n == 0)
            break;
        if (n != sizeof(reg))
            break;

        xData.push_back(static_cast<double>(reg.x));
        yData.push_back(static_cast<double>(reg.y));
        tData.push_back(static_cast<double>(reg.t));
        batData.push_back(static_cast<double>(reg.bat));
    }

    return !tData.isEmpty();
}

double MainWindow::interpolate(double t,
                               const QVector<double> &tVec,
                               const QVector<double> &yVec) const
{
    int n = tVec.size();
    if (n == 0)
        return 0.0;

    if (t <= tVec.front())
        return yVec.front();
    if (t >= tVec.back())
        return yVec.back();

    int i = 0;
    while (i < n - 1 && tVec[i+1] < t)
        ++i;

    double t1 = tVec[i];
    double t2 = tVec[i+1];
    double y1 = yVec[i];
    double y2 = yVec[i+1];

    double alpha = (t - t1) / (t2 - t1);
    return y1 + alpha * (y2 - y1);
}

int MainWindow::indexOfNearest(double value,
                               const QVector<double> &vec) const
{
    if (vec.isEmpty())
        return -1;

    int bestIndex = 0;
    double bestDiff = std::abs(vec[0] - value);

    for (int i = 1; i < vec.size(); ++i) {
        double d = std::abs(vec[i] - value);
        if (d < bestDiff) {
            bestDiff = d;
            bestIndex = i;
        }
    }
    return bestIndex;
}

double MainWindow::integrateBattery(double tMin, double tMax) const
{
    if (tData.isEmpty())
        return 0.0;
    if (tMax <= tMin)
        return 0.0;

    double t0 = std::max(tMin, tData.front());
    double t1 = std::min(tMax, tData.back());
    if (t1 <= t0)
        return 0.0;

    QVector<double> tt;
    QVector<double> bb;

    tt.push_back(t0);
    bb.push_back(interpolate(t0, tData, batData));

    for (int i = 0; i < tData.size(); ++i) {
        double t = tData[i];
        if (t > t0 && t < t1) {
            tt.push_back(t);
            bb.push_back(batData[i]);
        }
    }

    tt.push_back(t1);
    bb.push_back(interpolate(t1, tData, batData));

    double area = 0.0;
    for (int i = 0; i < tt.size() - 1; ++i) {
        double dt = tt[i+1] - tt[i];
        area += 0.5 * (bb[i] + bb[i+1]) * dt;
    }
    return area;
}

void MainWindow::plotAll()
{
    if (tData.isEmpty())
        return;

    ui->customPlot->clearGraphs();
    ui->customPlot->addGraph();
    ui->customPlot->graph(0)->setData(tData, xData);
    ui->customPlot->xAxis->setRange(tData.first(), tData.last());
    ui->customPlot->yAxis->rescale();
    ui->customPlot->replot();

    ui->customPlot_2->clearGraphs();
    ui->customPlot_2->addGraph();
    ui->customPlot_2->graph(0)->setData(tData, yData);
    ui->customPlot_2->xAxis->setRange(tData.first(), tData.last());
    ui->customPlot_2->yAxis->rescale();
    ui->customPlot_2->replot();

    ui->customPlot_3->clearGraphs();
    ui->customPlot_3->addGraph();
    ui->customPlot_3->graph(0)->setData(tData, batData);
    ui->customPlot_3->xAxis->setRange(tData.first(), tData.last());
    ui->customPlot_3->yAxis->rescale();
    ui->customPlot_3->replot();
}

void MainWindow::on_pushButton_clicked()
{
    QString fileName = QFileDialog::getOpenFileName(
        this,
        "Abrir archivo de datos del dron",
        QString(),
        "Archivos de datos (*.dat);;Todos (*.*)");
    if (fileName.isEmpty())
        return;

    if (!loadFile(fileName)) {
        QMessageBox::warning(this, "Error","No se pudo leer el archivo.");
        return;
    }

    plotAll();
}

void MainWindow::on_pushbutton_clicked()
{
    if (tData.isEmpty()) {
        QMessageBox::warning(this, "Error","Primero hay que cargar el archivo plot .");
        return;
    }

    QString tText   = ui->time->text().trimmed();
    QString xText   = ui->xcoord->text().trimmed();
    QString yText   = ui->ycoord->text().trimmed();
    QString batText = ui->bat->text().trimmed();

    int filled = 0;
    if (!tText.isEmpty())   ++filled;
    if (!xText.isEmpty())   ++filled;
    if (!yText.isEmpty())   ++filled;
    if (!batText.isEmpty()) ++filled;

    if (filled == 0) {
        QMessageBox::warning(this, "Error","Ingrese time, x, y o bat.");
        return;
    }
    if (filled > 1) {
        QMessageBox::warning(this, "Error","Ingrese solo una variable de (time o x o y o bat).");
        return;
    }

    double t = 0.0, x = 0.0, y = 0.0, bat = 0.0;

    if (!tText.isEmpty()) {
        bool ok = false;
        double tQuery = tText.toDouble(&ok);
        if (!ok) {
            QMessageBox::warning(this, "Error","Tiempo incorrecto en 'time'.");
            return;
        }
        t   = tQuery;
        x   = interpolate(tQuery, tData, xData);
        y   = interpolate(tQuery, tData, yData);
        bat = interpolate(tQuery, tData, batData);
    } else if (!xText.isEmpty()) {
        bool ok = false;
        double xQuery = xText.toDouble(&ok);
        if (!ok) {
            QMessageBox::warning(this, "Error","Valor incorrecto en 'x coord'.");
            return;
        }
        int idx = indexOfNearest(xQuery, xData);
        if (idx < 0) return;
        t   = tData[idx];
        x   = xData[idx];
        y   = yData[idx];
        bat = batData[idx];
    } else if (!yText.isEmpty()) {
        bool ok = false;
        double yQuery = yText.toDouble(&ok);
        if (!ok) {
            QMessageBox::warning(this, "Error", "Valor incorrecto en 'y coord'.");
            return;
        }
        int idx = indexOfNearest(yQuery, yData);
        if (idx < 0) return;
        t   = tData[idx];
        x   = xData[idx];
        y   = yData[idx];
        bat = batData[idx];
    } else if (!batText.isEmpty()) {
        bool ok = false;
        double batQuery = batText.toDouble(&ok);
        if (!ok) {
            QMessageBox::warning(this, "Error", "Valor incorrecto en  'bat'.");
            return;
        }
        int idx = indexOfNearest(batQuery, batData);
        if (idx < 0) return;
        t   = tData[idx];
        x   = xData[idx];
        y   = yData[idx];
        bat = batData[idx];
    }

    ui->time->setText(QString::number(t,   'g', 8));
    ui->xcoord->setText(QString::number(x, 'g', 8));
    ui->ycoord->setText(QString::number(y, 'g', 8));
    ui->bat->setText(QString::number(bat, 'g', 8));
}

void MainWindow::on_compute_clicked()
{
    if (tData.isEmpty()) {
        QMessageBox::warning(this, "Error", "Primero hay que cargar el archivo Plot.");
        return;
    }

    bool ok1 = false, ok2 = false;
    double tmin = ui->tmin->text().toDouble(&ok1);
    double tmax = ui->tmax->text().toDouble(&ok2);

    if (!ok1 || !ok2) {
        QMessageBox::warning(this, "Error","t min o t max incorrectos.");
        return;
    }

    double area = integrateBattery(tmin, tmax);
    ui->energy->setText(QString::number(area, 'g', 10));
}

