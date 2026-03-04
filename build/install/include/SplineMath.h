#pragma once

#include <vector>
#include <QVector>
#include <QPointF>

class CubicSpline {
public:
    void build(const std::vector<double>& x, const std::vector<double>& y);
    
    // Evaluate at a single point
    double evaluate(double xVal) const;
    
    // Generate points for a specific range with a given step
    void generatePoints(double startX, double endX, double step, QVector<QPointF>& outPoints) const;

    bool isValid() const { return !m_x.empty(); }

private:
    std::vector<double> m_x; // Local copy of knots for search efficiency (or we could store pointer if guaranteed sorted/immutable during render)
    // We keep local copy of x knots because spline coefficients depend on them. If data changes, we rebuild.
    std::vector<double> m_a, m_b, m_c, m_d;
};

class SplineMath {
public:
    // Deprecated static helper
    static void computeSpline(const std::vector<double>& x, const std::vector<double>& y, QVector<QPointF>& outPoints, int density = 10);
};