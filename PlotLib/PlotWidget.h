#pragma once

#include <QOpenGLWidget>
#include <QOpenGLExtraFunctions>
#include <QOpenGLShaderProgram>
#include <QOpenGLBuffer>
#include <QOpenGLVertexArrayObject>
#include <QMatrix4x4>
#include <QMouseEvent>
#include <QWheelEvent>
#include "PlotData.h"

class PlotWidget : public QOpenGLWidget, protected QOpenGLExtraFunctions {
    Q_OBJECT

public:
    explicit PlotWidget(QWidget *parent = nullptr);
    ~PlotWidget();

    void addCurve(const PlotCurve& curve);
    void clearCurves();
    const QVector<PlotCurve>& getCurves() const { return m_curves; }
    void setView(float offsetX, float offsetY, float scaleX, float scaleY);
    
    void setAxisLabels(const QString& xLabel, const QString& xUnit, const QString& yLabel, const QString& yUnit);

    enum class AxisPosition {
        Side,
        Zero
    };
        void setAxisPosition(AxisPosition pos);
        void setPointsVisible(bool visible);
                    void setFontSize(int size);
                    void refreshData();
                    
                signals:
                    void dataModified();
                
                public:
                    // Convert screen coordinates to plot coordinates
                    QPointF screenToPlot(const QPointF& screenPos);
                    QPointF plotToScreen(const QPointF& plotPos);
                
                protected:
                    void initializeGL() override;        void resizeGL(int w, int h) override;
        void paintGL() override;
    
        void mousePressEvent(QMouseEvent *event) override;
        void mouseMoveEvent(QMouseEvent *event) override;
        void mouseReleaseEvent(QMouseEvent *event) override;
        void wheelEvent(QWheelEvent *event) override;
    
    private:
        void updateBuffers();
        void renderGrid();
        void renderCurves();
        void renderPoints();
        void renderSelection();
        void drawAxes(QPainter& p);
    
        QVector<PlotCurve> m_curves;
        
        // Axis Labels
        QString m_xLabel = "X Axis";
        QString m_xUnit;
        QString m_yLabel = "Y Axis";
        QString m_yUnit;
        AxisPosition m_axisPosition = AxisPosition::Side;
        
        // OpenGL Resources
        QOpenGLShaderProgram *m_program;
        QOpenGLBuffer m_vbo;
        QOpenGLVertexArrayObject m_vao;
    
        // View State
        float m_offsetX = 0.0f;
        float m_offsetY = 0.0f;
        float m_scaleX = 1.0f;
        float m_scaleY = 1.0f;
    
            // Interaction State
            QPoint m_lastMousePos;
            QPoint m_pressPos; // To detect click vs drag
            bool m_isPanning = false;
            bool m_isDragging = false;
            int m_selectedCurveIndex = -1;
            int m_selectedPointIndex = -1;
            
            QRect m_legendRect;
            QPoint m_legendPos; 
            bool m_isLegendDragging = false;
            
            // Layout Metrics (calculated from font)
            int m_lineHeight = 20;
            int m_margin = 10;
            int m_symbolWidth = 40;
            int m_legendGap = 10;
        
            void updateLayoutMetrics();
        
            // Constants
            const float POINT_HIT_RADIUS = 10.0f; // Screen pixels
        };
