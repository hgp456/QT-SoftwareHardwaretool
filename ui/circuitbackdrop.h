#ifndef EMBEDDED_TOOL_CIRCUITBACKDROP_H
#define EMBEDDED_TOOL_CIRCUITBACKDROP_H

#include <QWidget>

/** PCB-inspired hero backdrop: board tint, pin grid, copper traces. */
class CircuitBackdrop : public QWidget
{
public:
    explicit CircuitBackdrop(QWidget *parent = nullptr);

protected:
    void paintEvent(QPaintEvent *event) override;
};

#endif // EMBEDDED_TOOL_CIRCUITBACKDROP_H
