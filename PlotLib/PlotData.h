#pragma once

#include <vector>
#include <string>
#include "SplineMath.h"

enum class LineStyle {
    Solid,
    DottedLine,
    DottedPoints // Just points, no connecting line
};

enum class PointSymbol {
    None,
    Circle,
    Square,
    Cross
};

struct PlotCurve {
    std::string name;
    std::string xUnit;
    std::string yUnit;
    
    // Pointers to external data
    std::vector<double>* xData = nullptr;
    std::vector<double>* yData = nullptr;

    QColor color;
    LineStyle lineStyle = LineStyle::Solid;
    PointSymbol pointSymbol = PointSymbol::None;
    float lineWidth = 2.0f;
    float pointSize = 5.0f;

    // Spline data
    CubicSpline spline;
    // Render cache for the current view
    QVector<QPointF> renderPoints;
    
    bool dirty = true; // Needs spline rebuild
    bool visible = true;

    // Helpers to access data safely
    size_t size() const {
        if (!xData || !yData) return 0;
        return std::min(xData->size(), yData->size());
    }
    
    double x(size_t i) const { return (*xData)[i]; }
    double y(size_t i) const { return (*yData)[i]; }
    
    void setX(size_t i, double val) { (*xData)[i] = val; dirty = true; }
    void setY(size_t i, double val) { (*yData)[i] = val; dirty = true; }
};
