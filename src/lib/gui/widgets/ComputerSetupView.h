/*
 * Deskflow -- mouse and keyboard sharing utility
 * SPDX-FileCopyrightText: (C) 2026 Deskflow Developers
 * SPDX-License-Identifier: GPL-2.0-only WITH LicenseRef-OpenSSL-Exception
 */

#pragma once

#include "gui/ComputerSetupModel.h"
#include <QGraphicsView>
#include <QMap>
#include <QPointer>

class ComputerSetupModel;
class QAbstractItemModel;

class ComputerSetupView : public QGraphicsView
{
  Q_OBJECT
public:
  explicit ComputerSetupView(QWidget *parent);
  void setModel(QAbstractItemModel *model);
  ComputerSetupModel *model() const
  {
    return m_model;
  }
  void reset();
  void fitToContents()
  {
    fitLayout();
  }
  bool isLayoutValid() const;
Q_SIGNALS:
  void layoutEdited();
  void computerRemoved();

protected:
  void resizeEvent(QResizeEvent *event) override;
  void wheelEvent(QWheelEvent *event) override;
  void keyPressEvent(QKeyEvent *event) override;
  void mousePressEvent(QMouseEvent *event) override;
  void mouseMoveEvent(QMouseEvent *event) override;
  void mouseReleaseEvent(QMouseEvent *event) override;
  void mouseDoubleClickEvent(QMouseEvent *event) override;
  void dragEnterEvent(QDragEnterEvent *event) override;
  void dragMoveEvent(QDragMoveEvent *event) override;
  void dropEvent(QDropEvent *event) override;

private:
  void rebuild();
  void fitLayout();
  int computerAt(QPoint point) const;
  void removeSelected();
  void persistPositions();
  QPointer<ComputerSetupModel> m_model;
  QMap<int, QGraphicsItem *> m_items;
  QPoint m_pressPosition;
  QPointF m_originalPosition;
  int m_draggedComputer = -1;
  bool m_rebuildPending = false;
  bool m_fitted = false;
};
