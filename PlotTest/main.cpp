#include <QApplication>
#include <QMainWindow>
#include <QGridLayout>
#include <QPushButton>
#include <QDockWidget>
#include "../PlotLib/PlotWidget.h"
#include <cmath>
#include <vector>
#include <memory>

int main(int argc, char *argv[])
{
    QApplication app(argc, argv);
    
    QMainWindow window;
    window.resize(1200, 800);
    
    // Shared Data - Polynomials (degree <= 5)
    // Range: -2.0 to 2.0 with 50 points
    // Using pointers to ensure data sharing
    static std::vector<double> v_a;
    static std::vector<double> v_b;
    static std::vector<double> v_c;
    static std::vector<double> v_d;
    
    v_a.clear(); v_b.clear(); v_c.clear(); v_d.clear();

    for(int i=0; i<=50; ++i) {
        double x = -2.0 + (4.0 * i) / 50.0;
        
        // P1: x^2 (Parabola)
        v_a.push_back(x * x); 
        
        // P2: x^3 (Cubic)
        v_b.push_back(x * x * x);
        
        // P3: 0.5*x^4 - 2*x^2 (Quartic, W-shape)
        v_c.push_back(0.5 * std::pow(x, 4) - 2.0 * x * x);
        
        // P4: 0.1*x^5 - x (Quintic)
        v_d.push_back(0.1 * std::pow(x, 5) - x);
    }
    
    QWidget *centralWidget = new QWidget;
    QGridLayout *layout = new QGridLayout(centralWidget);
    
    PlotWidget *plots[4];
    
    // Create 4 Plots
    for(int i=0; i<4; ++i) {
        plots[i] = new PlotWidget;
        layout->addWidget(plots[i], i/2, i%2);
    }
    
    // Plot 0: A vs B (Parabola vs Cubic)
    PlotCurve c0;
    c0.name = "A (x^2) vs B (x^3)";
    c0.xData = &v_a;
    c0.yData = &v_b;
    c0.color = Qt::cyan;
    c0.pointSymbol = PointSymbol::Circle;
    plots[0]->addCurve(c0);
    plots[0]->setAxisLabels("A", "", "B", "");
    plots[0]->setView(0, -8, 5, 20); 

    // Plot 1: C vs D (Quartic vs Quintic)
    PlotCurve c1;
    c1.name = "C (Quartic) vs D (Quintic)";
    c1.xData = &v_c;
    c1.yData = &v_d;
    c1.color = Qt::magenta;
    c1.pointSymbol = PointSymbol::Square;
    plots[1]->addCurve(c1);
    plots[1]->setAxisLabels("C", "", "D", "");
    plots[1]->setView(-2, -3, 6, 6);

    // Plot 2: A vs C (Parabola vs Quartic)
    PlotCurve c2;
    c2.name = "A (x^2) vs C (Quartic)";
    c2.xData = &v_a;
    c2.yData = &v_c;
    c2.color = Qt::yellow;
    c2.pointSymbol = PointSymbol::Cross;
    plots[2]->addCurve(c2);
    plots[2]->setAxisLabels("A", "", "C", "");
    plots[2]->setView(0, -2.5, 5, 5);

    // Plot 3: B vs D (Cubic vs Quintic)
    PlotCurve c3;
    c3.name = "B (x^3) vs D (Quintic)";
    c3.xData = &v_b;
    c3.yData = &v_d;
    c3.color = Qt::green;
    c3.pointSymbol = PointSymbol::Circle;
    plots[3]->addCurve(c3);
    plots[3]->setAxisLabels("B", "", "D", "");
    plots[3]->setView(-8, -3, 16, 6);
    
    // Connect Update Signals
    for(int i=0; i<4; ++i) {
        QObject::connect(plots[i], &PlotWidget::dataModified, [plots, i]() {
            for(int j=0; j<4; ++j) {
                if(i != j) {
                    plots[j]->refreshData();
                }
            }
        });
    }

    window.setCentralWidget(centralWidget);
    window.show();
    
    return app.exec();
}