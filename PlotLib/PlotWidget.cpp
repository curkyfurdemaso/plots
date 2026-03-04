#include "PlotWidget.h"
#include <QPainter>
#include <QMatrix4x4>
#include <QtMath>
#include <QVector2D>
#include <QDebug>

PlotWidget::PlotWidget(QWidget *parent)
    : QOpenGLWidget(parent), m_program(nullptr)
{
    setFocusPolicy(Qt::StrongFocus);
}

PlotWidget::~PlotWidget()
{
    makeCurrent();
    delete m_program;
    m_vbo.destroy();
    m_vao.destroy();
    doneCurrent();
}

void PlotWidget::addCurve(const PlotCurve& curve)
{
    m_curves.append(curve);
    if(curve.xData && curve.yData) {
        m_curves.last().spline.build(*curve.xData, *curve.yData);
    }
    m_curves.last().dirty = false;
    update();
}

void PlotWidget::clearCurves()
{
    m_curves.clear();
    update();
}

void PlotWidget::setView(float offsetX, float offsetY, float scaleX, float scaleY)
{
    m_offsetX = offsetX;
    m_offsetY = offsetY;
    m_scaleX = scaleX;
    m_scaleY = scaleY;
    update();
}

void PlotWidget::setAxisLabels(const QString& xLabel, const QString& xUnit, const QString& yLabel, const QString& yUnit)
{
    m_xLabel = xLabel;
    m_xUnit = xUnit;
    m_yLabel = yLabel;
    m_yUnit = yUnit;
    update();
}

void PlotWidget::setAxisPosition(AxisPosition pos)
{
    m_axisPosition = pos;
    update();
}

void PlotWidget::setPointsVisible(bool visible)
{
    for(auto& curve : m_curves) {
        if (visible) {
            if (curve.pointSymbol == PointSymbol::None) {
                curve.pointSymbol = PointSymbol::Circle;
            }
        } else {
            curve.pointSymbol = PointSymbol::None;
        }
    }
    update();
}

void PlotWidget::setFontSize(int size)
{
    QFont f = font();
    f.setPointSize(size);
    setFont(f);
    updateLayoutMetrics();
    update();
}

void PlotWidget::updateLayoutMetrics()
{
    QFontMetrics fm(font());
    m_lineHeight = fm.height() + 6; 
    m_margin = m_lineHeight / 2;
    m_symbolWidth = m_lineHeight * 2;
    m_legendGap = m_lineHeight / 2;
}

void PlotWidget::refreshData()
{
    for(auto& c : m_curves) {
        c.dirty = true;
    }
    update();
}

void PlotWidget::initializeGL()
{
    initializeOpenGLFunctions();
    glClearColor(0.1f, 0.1f, 0.1f, 1.0f);
    glEnable(GL_MULTISAMPLE);

    m_program = new QOpenGLShaderProgram();
    m_program->addShaderFromSourceCode(QOpenGLShader::Vertex,
        R"(#version 330 core
        in vec2 position;
        uniform mat4 mvp;
        void main() {
            gl_Position = mvp * vec4(position, 0.0, 1.0);
        })");
    m_program->addShaderFromSourceCode(QOpenGLShader::Fragment,
        R"(#version 330 core
        uniform vec4 color;
        uniform int linePattern; // 0: Solid, 1: DottedLine
        uniform float screenSize; 
        out vec4 fragColor;
        void main() {
            if (linePattern == 1) {
                float dist = gl_FragCoord.x + gl_FragCoord.y;
                if (mod(dist, 10.0) < 5.0) discard;
            }
            fragColor = color;
        })");
    m_program->link();

    m_vao.create();
    m_vao.bind();
    
    m_vbo.create();
    m_vbo.bind();
    m_vbo.allocate(1024 * 1024 * sizeof(float)); 

    m_program->enableAttributeArray("position");
    m_program->setAttributeBuffer("position", GL_FLOAT, 0, 2);
    
    m_vbo.release();
    m_vao.release();
    
    updateLayoutMetrics();
}

void PlotWidget::resizeGL(int w, int h)
{
}

void PlotWidget::paintGL()
{
    glClear(GL_COLOR_BUFFER_BIT);

    if (!m_program) return;

    m_program->bind();
    m_vao.bind();
    
    float viewW = width() / m_scaleX;
    float viewH = height() / m_scaleY;
    
    QMatrix4x4 mvp;
    mvp.setToIdentity();
    mvp.ortho(m_offsetX, m_offsetX + viewW, m_offsetY, m_offsetY + viewH, -1, 1);
    m_program->setUniformValue("mvp", mvp);

    double step = (viewW / width()) * 2.0;
    if (step <= 1e-9) step = 1e-9;

    for (int i = 0; i < m_curves.size(); ++i) {
        auto& curve = m_curves[i];
        if (!curve.visible || !curve.xData || !curve.yData) continue;
        
        if (curve.dirty) {
            curve.spline.build(*curve.xData, *curve.yData);
            curve.dirty = false;
        }

        m_program->setUniformValue("color", curve.color);
        
        int pattern = 0;
        if (curve.lineStyle == LineStyle::DottedLine) pattern = 1;
        m_program->setUniformValue("linePattern", pattern);
        
        // 1. Render Spline
        if (curve.lineStyle != LineStyle::DottedPoints) {
            double startX = m_offsetX - viewW * 0.1; 
            double endX = m_offsetX + viewW * 1.1;
            
            curve.spline.generatePoints(startX, endX, step, curve.renderPoints);

            if (curve.renderPoints.size() > 1) {
                std::vector<float> data;
                data.reserve(curve.renderPoints.size() * 2);
                for(const auto& pt : curve.renderPoints) {
                    data.push_back(static_cast<float>(pt.x()));
                    data.push_back(static_cast<float>(pt.y()));
                }

                m_vbo.bind();
                if (data.size() * sizeof(float) > 1024 * 1024) {
                    m_vbo.allocate(data.data(), data.size() * sizeof(float));
                } else {
                    m_vbo.write(0, data.data(), data.size() * sizeof(float));
                }
                m_vbo.release();

                glLineWidth(curve.lineWidth);
                glDrawArrays(GL_LINE_STRIP, 0, curve.renderPoints.size());
            }
        }

        // 2. Render Points
        m_program->setUniformValue("linePattern", 0);
        
        if (curve.pointSymbol != PointSymbol::None || curve.lineStyle == LineStyle::DottedPoints) {
             std::vector<float> data;
             size_t pts = curve.size();
             data.reserve(pts * 2);
             for(size_t j=0; j<pts; ++j) {
                 double valX = curve.x(j);
                 if (valX >= m_offsetX - viewW && valX <= m_offsetX + 2*viewW) {
                     data.push_back(static_cast<float>(valX));
                     data.push_back(static_cast<float>(curve.y(j)));
                 }
             }
             
             if (!data.empty()) {
                 m_vbo.bind();
                 if (data.size() * sizeof(float) > 1024 * 1024) {
                    m_vbo.allocate(data.data(), data.size() * sizeof(float));
                 } else {
                    m_vbo.write(0, data.data(), data.size() * sizeof(float));
                 }
                 m_vbo.release();

                 glPointSize(curve.pointSize);
                 glDrawArrays(GL_POINTS, 0, data.size() / 2);
             }
        }
    }

    m_vao.release();
    m_program->release();
    
    QPainter p(this);
    p.setRenderHint(QPainter::Antialiasing);
    
    drawAxes(p);

    p.setPen(Qt::white);
    
    // Legend
    QFontMetrics fm(font());
    
    int maxTextWidth = 0;
    for(const auto& c : m_curves) {
        maxTextWidth = std::max(maxTextWidth, fm.horizontalAdvance(QString::fromStdString(c.name)));
    }
    
    int legendWidth = m_margin * 2 + m_symbolWidth + m_legendGap + maxTextWidth;
    int legendHeight = m_margin * 2 + m_curves.size() * m_lineHeight;
    
    if (m_legendPos.isNull()) {
        m_legendPos = QPoint(width() - legendWidth - m_margin, m_margin);
    }
    
    m_legendRect = QRect(m_legendPos.x(), m_legendPos.y(), legendWidth, legendHeight);
    
    // Background Frame
    p.setPen(Qt::white);
    p.setBrush(QColor(0, 0, 0, 150));
    p.drawRect(m_legendRect);
    
    // Items
    int ly = m_legendRect.top() + m_margin;
    
    for(const auto& c : m_curves) {
        int textBaseY = ly + fm.ascent() + (m_lineHeight - fm.height()) / 2;
        int centerY = ly + m_lineHeight / 2;
        int centerX = m_legendRect.left() + m_margin + m_symbolWidth / 2;
        
        QColor seriesColor = c.color;
        if (!c.visible) seriesColor.setAlpha(100);
        
        // Draw Line Sample
        if (c.lineStyle != LineStyle::DottedPoints) {
            p.setPen(QPen(seriesColor, 2));
            if (c.lineStyle == LineStyle::DottedLine) p.setPen(QPen(seriesColor, 2, Qt::DotLine));
            p.drawLine(m_legendRect.left() + m_margin, centerY, m_legendRect.left() + m_margin + m_symbolWidth, centerY);
        }
        
        // Draw Point Sample
        if (c.pointSymbol != PointSymbol::None) {
             p.setBrush(Qt::NoBrush);
             p.setPen(QPen(seriesColor, 1));
             p.drawEllipse(QPointF(centerX, centerY), 3, 3);
        }
        
        // Text
        p.setPen(c.visible ? Qt::white : Qt::gray);
        p.drawText(m_legendRect.left() + m_margin + m_symbolWidth + m_legendGap, textBaseY, QString::fromStdString(c.name));
        
        ly += m_lineHeight;
    }
    
    // Selection
    if (m_selectedCurveIndex != -1 && m_selectedPointIndex != -1) {
        auto& c = m_curves[m_selectedCurveIndex];
        // Ensure data is valid
        if(c.size() > m_selectedPointIndex) {
            QPointF pt(c.x(m_selectedPointIndex), c.y(m_selectedPointIndex));
            QPointF screenPt = plotToScreen(pt);
            p.setPen(Qt::yellow);
            p.setBrush(Qt::NoBrush);
            p.drawEllipse(screenPt, 8, 8);
            p.drawText(screenPt + QPointF(10, -10), QString("(%1, %2)").arg(pt.x()).arg(pt.y()));
        }
    }
}

void PlotWidget::drawAxes(QPainter& p)
{
    p.setPen(QPen(Qt::lightGray, 1));
    
    QFontMetrics fm(font());
    int tickSize = fm.height() / 2;
    int margin = fm.height() * 2; 
    
    int w = width();
    int h = height();
    
    int leftMargin = margin + 20;
    int bottomMargin = margin + 10;
    
    float viewW = w / m_scaleX;
    float viewH = h / m_scaleY;
    float startX = m_offsetX;
    float endX = m_offsetX + viewW;
    float startY = m_offsetY;
    float endY = m_offsetY + viewH;

    float stepX = pow(10, floor(log10(viewW / 10.0)));
    if (viewW / stepX < 5) stepX /= 2.0;
    if (viewW / stepX > 20) stepX *= 2.0;
    
    float stepY = pow(10, floor(log10(viewH / 10.0)));
    if (viewH / stepY < 5) stepY /= 2.0;
    if (viewH / stepY > 20) stepY *= 2.0;
    
    float xAxisScreenY = h - bottomMargin;
    float yAxisScreenX = leftMargin;
    
    if (m_axisPosition == AxisPosition::Zero) {
        QPointF origin = plotToScreen(QPointF(0, 0));
        xAxisScreenY = origin.y();
        yAxisScreenX = origin.x();
    }

    // X Grid
    float currentX = floor(startX / stepX) * stepX;
    while (currentX <= endX + stepX) {
        QPointF screenPt = plotToScreen(QPointF(currentX, startY));
        if (screenPt.x() >= -50 && screenPt.x() <= w + 50) {
            p.setPen(QPen(QColor(60, 60, 60), 1, Qt::DotLine));
            p.drawLine(screenPt.x(), 0, screenPt.x(), h);
            
            p.setPen(Qt::lightGray);
            p.drawLine(screenPt.x(), xAxisScreenY, screenPt.x(), xAxisScreenY + tickSize);
            p.drawText(screenPt.x() - 20, xAxisScreenY + margin, QString::number(currentX, 'g', 4));
        }
        currentX += stepX;
    }

    // Y Grid
    float currentY = floor(startY / stepY) * stepY;
    while (currentY <= endY + stepY) {
        QPointF screenPt = plotToScreen(QPointF(startX, currentY));
        if (screenPt.y() >= -50 && screenPt.y() <= h + 50) {
            p.setPen(QPen(QColor(60, 60, 60), 1, Qt::DotLine));
            p.drawLine(0, screenPt.y(), w, screenPt.y());

            p.setPen(Qt::lightGray);
            p.drawLine(yAxisScreenX - tickSize, screenPt.y(), yAxisScreenX, screenPt.y());
            p.drawText(yAxisScreenX - margin - 10, screenPt.y() + tickSize/2, QString::number(currentY, 'g', 4));
        }
        currentY += stepY;
    }
    
    p.setPen(QPen(Qt::white, 2));
    
    if (m_axisPosition == AxisPosition::Side) {
        p.drawLine(leftMargin, 0, leftMargin, h - bottomMargin);
        p.drawLine(leftMargin, h - bottomMargin, w, h - bottomMargin);
        
        QString xStr = m_xLabel;
        if (!m_xUnit.isEmpty()) xStr += " [" + m_xUnit + "]";
        p.drawText(w / 2, h - 5, xStr);
        
        QString yStr = m_yLabel;
        if (!m_yUnit.isEmpty()) yStr += " [" + m_yUnit + "]";
        p.save();
        p.translate(15, h / 2);
        p.rotate(-90);
        p.drawText(0, 0, yStr);
        p.restore();
    } else {
        p.drawLine(0, xAxisScreenY, w, xAxisScreenY);
        p.drawLine(yAxisScreenX, 0, yAxisScreenX, h);
        
        QString xStr = m_xLabel;
        if (!m_xUnit.isEmpty()) xStr += " [" + m_xUnit + "]";
        p.drawText(w - 100, xAxisScreenY - 5, xStr);
        
        QString yStr = m_yLabel;
        if (!m_yUnit.isEmpty()) yStr += " [" + m_yUnit + "]";
        p.drawText(yAxisScreenX + 5, 20, yStr);
    }
}

QPointF PlotWidget::screenToPlot(const QPointF& screenPos)
{
    float nx = screenPos.x() / width();
    float ny = (height() - screenPos.y()) / height();
    
    float viewW = width() / m_scaleX;
    float viewH = height() / m_scaleY;
    
    float px = m_offsetX + nx * viewW;
    float py = m_offsetY + ny * viewH;
    
    return QPointF(px, py);
}

QPointF PlotWidget::plotToScreen(const QPointF& plotPos)
{
    float viewW = width() / m_scaleX;
    float viewH = height() / m_scaleY;
    
    float nx = (plotPos.x() - m_offsetX) / viewW;
    float ny = (plotPos.y() - m_offsetY) / viewH;
    
    float sx = nx * width();
    float sy = height() - (ny * height()); 
    
    return QPointF(sx, sy);
}

void PlotWidget::mousePressEvent(QMouseEvent *event)
{
    m_lastMousePos = event->pos();
    m_pressPos = event->pos();
    m_isLegendDragging = false;
    
    // Check Legend Click
    if (m_legendRect.contains(event->pos())) {
        return; // Wait for release or move
    }

    QPointF plotPos = screenToPlot(event->position());
    
    m_selectedCurveIndex = -1;
    m_selectedPointIndex = -1;
    
    float viewW = width() / m_scaleX;
    float hitRadiusPlot = POINT_HIT_RADIUS / m_scaleX;
    
    for (int i = 0; i < m_curves.size(); ++i) {
        if (!m_curves[i].visible) continue;
        const auto& c = m_curves[i];
        if(!c.xData || !c.yData) continue;
        
        auto it = std::lower_bound(c.xData->begin(), c.xData->end(), m_offsetX - hitRadiusPlot);
        int idx = std::distance(c.xData->begin(), it);
        
        for (int j = idx; j < c.xData->size(); ++j) {
            if (c.x(j) > m_offsetX + viewW + hitRadiusPlot) break;
            
            QPointF pt(c.x(j), c.y(j));
            QPointF sPt = plotToScreen(pt);
            
            float dist = QVector2D(sPt - event->position()).length();
            if (dist < POINT_HIT_RADIUS) {
                m_selectedCurveIndex = i;
                m_selectedPointIndex = j;
                m_isDragging = true;
                update();
                return;
            }
        }
    }
    
    m_isPanning = true;
}

void PlotWidget::mouseMoveEvent(QMouseEvent *event)
{
    QPointF currentPos = event->position();
    QPointF delta = currentPos - m_lastMousePos;
    
    if (m_legendRect.contains(m_pressPos)) {
        if (!m_isLegendDragging && (event->pos() - m_pressPos).manhattanLength() > 5) {
            m_isLegendDragging = true;
        }
        
        if (m_isLegendDragging) {
            QPoint diff = event->pos() - m_lastMousePos;
            m_legendPos += diff;
            update();
        }
    }
    else if (m_isDragging && m_selectedCurveIndex != -1) {
        QPointF newPlotPos = screenToPlot(currentPos);
        auto& c = m_curves[m_selectedCurveIndex];
        
        // Modify external buffer
        c.setX(m_selectedPointIndex, newPlotPos.x());
        c.setY(m_selectedPointIndex, newPlotPos.y());
        
        c.dirty = true;
        emit dataModified(); // Notify about change
        update();
    }
    else if (m_isPanning) {
        float dx = delta.x() / m_scaleX;
        float dy = -delta.y() / m_scaleY;
        
        m_offsetX -= dx;
        m_offsetY -= dy;
        update();
    }
    
    m_lastMousePos = event->pos();
}

void PlotWidget::mouseReleaseEvent(QMouseEvent *event)
{
    if (m_legendRect.contains(m_pressPos) && m_legendRect.contains(event->pos()) && !m_isLegendDragging) {
        // Handle Legend Click
        int relativeY = event->pos().y() - (m_legendRect.top() + m_margin);
        int index = -1;
        
        // Use double precision or strict interval check to avoid off-by-one errors
        if (relativeY >= 0) {
             index = relativeY / m_lineHeight;
        }

        if (index >= 0 && index < m_curves.size()) {
            // Check horizontal position
            int localX = event->pos().x() - m_legendRect.left();
            int splitX = m_margin + m_symbolWidth + m_legendGap / 2;
            
            if (localX > splitX) {
                // Clicked on Text -> Toggle Visibility
                m_curves[index].visible = !m_curves[index].visible;
            } else {
                // Clicked on Symbol -> Cycle Style
                auto& c = m_curves[index];
                
                // Logic:
                // 1. Solid Line -> Points Only
                // 2. Points Only -> Line + Points
                // 3. Line + Points -> Solid Line
                
                bool hasLine = (c.lineStyle != LineStyle::DottedPoints);
                bool hasPoints = (c.pointSymbol != PointSymbol::None);
                
                if (hasLine && !hasPoints) {
                    // Solid Line -> Points Only
                    c.lineStyle = LineStyle::DottedPoints;
                    c.pointSymbol = PointSymbol::Circle;
                } else if (!hasLine && hasPoints) {
                    // Points Only -> Line + Points
                    c.lineStyle = LineStyle::Solid;
                    c.pointSymbol = PointSymbol::Circle;
                } else {
                    // Line + Points (or weird state) -> Solid Line
                    c.lineStyle = LineStyle::Solid;
                    c.pointSymbol = PointSymbol::None;
                }
            }
            update();
        }
    }

    m_isDragging = false;
    m_isPanning = false;
    m_isLegendDragging = false;
}

void PlotWidget::wheelEvent(QWheelEvent *event)
{
    float zoomFactor = 1.1f;
    if (event->angleDelta().y() < 0) zoomFactor = 1.0f / zoomFactor;
    
    QPointF mousePlotPos = screenToPlot(event->position());
    
    m_scaleX *= zoomFactor;
    m_scaleY *= zoomFactor;
    
    m_offsetX = mousePlotPos.x() - (event->position().x() / width() * (width() / m_scaleX));
    m_offsetY = mousePlotPos.y() - ((height() - event->position().y()) / height() * (height() / m_scaleY));
    
    update();
}