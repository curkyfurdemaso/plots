#include "SplineMath.h"
#include <algorithm>
#include <cmath>

void CubicSpline::build(const std::vector<double>& x, const std::vector<double>& y) {
    m_x = x;
    int n = x.size() - 1;
    
    if (n < 1) {
        m_a.clear(); m_b.clear(); m_c.clear(); m_d.clear();
        return;
    }

    m_a.resize(n + 1);
    m_b.resize(n);
    m_c.resize(n + 1);
    m_d.resize(n);

    for (int i = 0; i <= n; ++i) m_a[i] = y[i];

    std::vector<double> h(n);
    for (int i = 0; i < n; ++i) h[i] = x[i + 1] - x[i];

    std::vector<double> alpha(n);
    for (int i = 1; i < n; ++i) {
        alpha[i] = 3.0 * (m_a[i + 1] - m_a[i]) / h[i] - 3.0 * (m_a[i] - m_a[i - 1]) / h[i - 1];
    }

    std::vector<double> l(n + 1), mu(n + 1), z(n + 1);
    l[0] = 1.0;
    mu[0] = 0.0;
    z[0] = 0.0;

    for (int i = 1; i < n; ++i) {
        l[i] = 2.0 * (x[i + 1] - x[i - 1]) - h[i - 1] * mu[i - 1];
        mu[i] = h[i] / l[i];
        z[i] = (alpha[i] - h[i - 1] * z[i - 1]) / l[i];
    }

    l[n] = 1.0;
    z[n] = 0.0;
    m_c[n] = 0.0;

    for (int j = n - 1; j >= 0; --j) {
        m_c[j] = z[j] - mu[j] * m_c[j + 1];
        m_b[j] = (m_a[j + 1] - m_a[j]) / h[j] - h[j] * (m_c[j + 1] + 2.0 * m_c[j]) / 3.0;
        m_d[j] = (m_c[j + 1] - m_c[j]) / (3.0 * h[j]);
    }
}

double CubicSpline::evaluate(double xVal) const {
    if (m_x.empty()) return 0.0;
    if (xVal <= m_x.front()) return m_a.front();
    if (xVal >= m_x.back()) return m_a.back();

    // Binary search for the interval
    auto it = std::lower_bound(m_x.begin(), m_x.end(), xVal);
    int i = std::distance(m_x.begin(), it) - 1;
    if (i < 0) i = 0;
    if (i >= (int)m_b.size()) i = m_b.size() - 1;

    double dx = xVal - m_x[i];
    return m_a[i] + m_b[i] * dx + m_c[i] * dx * dx + m_d[i] * dx * dx * dx;
}

void CubicSpline::generatePoints(double startX, double endX, double step, QVector<QPointF>& outPoints) const {
    outPoints.clear();
    if (m_x.size() < 2) {
        // Fallback for single point or empty
        if (!m_x.empty() && startX <= m_x[0] && endX >= m_x[0]) {
             outPoints.append(QPointF(m_x[0], m_a[0]));
        }
        return;
    }

    // Clamp range
    double rangeMin = std::max(startX, m_x.front());
    double rangeMax = std::min(endX, m_x.back());
    
    if (rangeMin > rangeMax) return;
    
    // Reserve estimation
    int count = static_cast<int>((rangeMax - rangeMin) / step) + 2;
    outPoints.reserve(count);

    // Find start index
    auto it = std::lower_bound(m_x.begin(), m_x.end(), rangeMin);
    int idx = std::distance(m_x.begin(), it);
    if (idx > 0 && m_x[idx] > rangeMin) idx--;
    if (idx >= (int)m_x.size() - 1) idx = m_x.size() - 2;

    double currentX = rangeMin;
    while (currentX <= rangeMax) {
        // Advance idx if needed
        while (idx < (int)m_x.size() - 2 && currentX >= m_x[idx + 1]) {
            idx++;
        }
        
        double dx = currentX - m_x[idx];
        double y = m_a[idx] + m_b[idx] * dx + m_c[idx] * dx * dx + m_d[idx] * dx * dx * dx;
        outPoints.append(QPointF(currentX, y));
        
        currentX += step;
    }
}

// Compatibility wrapper
void SplineMath::computeSpline(const std::vector<double>& x, const std::vector<double>& y, QVector<QPointF>& outPoints, int density) {
    CubicSpline spline;
    spline.build(x, y);
    
    if (x.empty()) {
        outPoints.clear();
        return;
    }
    
    outPoints.clear();
    int n = x.size() - 1;
    for (int i = 0; i < n; ++i) {
        double step = (x[i+1] - x[i]) / density;
        for (int k = 0; k < density; ++k) {
            double val = x[i] + k * step;
            outPoints.append(QPointF(val, spline.evaluate(val)));
        }
    }
    outPoints.append(QPointF(x.back(), y.back()));
}