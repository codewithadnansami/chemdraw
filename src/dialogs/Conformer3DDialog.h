#pragma once

#include <QDialog>
#include "model/Molecule.h"

class QPainter;

namespace MolForge {

class Conformer3DWidget : public QWidget {
    Q_OBJECT
public:
    explicit Conformer3DWidget(const Molecule &mol, QWidget *parent = nullptr);

    enum class DisplayStyle { BallAndStick, SpaceFilling, Wireframe };
    void setDisplayStyle(DisplayStyle style) { m_style = style; update(); }
    void resetOrientation();
    bool hasGeneratedConformer() const { return m_hasGeneratedConformer; }

protected:
    void paintEvent(QPaintEvent *event) override;
    void mousePressEvent(QMouseEvent *event) override;
    void mouseMoveEvent(QMouseEvent *event) override;
    void wheelEvent(QWheelEvent *event) override;

private:
    Molecule m_mol3D;
    bool m_hasGeneratedConformer{false};
    DisplayStyle m_style{DisplayStyle::BallAndStick};
    double m_rotX{25.0};
    double m_rotY{-35.0};
    double m_zoom{1.2};
    QPoint m_lastMousePos;

    struct ProjectedAtom {
        uint64_t id;
        QString element;
        double x, y, z;
        double radius;
        QColor color;
    };
};

class Conformer3DDialog : public QDialog {
    Q_OBJECT
public:
    explicit Conformer3DDialog(const Molecule &mol, QWidget *parent = nullptr);

private:
    Conformer3DWidget *m_viewer{nullptr};
};

} // namespace MolForge
