/*
 * Deskflow -- mouse and keyboard sharing utility
 * SPDX-FileCopyrightText: (C) 2026 Deskflow Developers
 * SPDX-License-Identifier: GPL-2.0-only WITH LicenseRef-OpenSSL-Exception
 */

#include "ComputerSetupView.h"
#include "ComputerSetupModel.h"
#include "config/DisplayLayout.h"
#include "dialogs/ComputerSettingsDialog.h"

#include <QApplication>
#include <QDrag>
#include <QDragEnterEvent>
#include <QDropEvent>
#include <QGraphicsRectItem>
#include <QGraphicsScene>
#include <QKeyEvent>
#include <QMimeData>
#include <QMouseEvent>
#include <QPainter>
#include <QScrollBar>
#include <QSet>
#include <QTimer>
#include <QWheelEvent>
#include <cmath>

namespace {
// Hierarchy: display shapes first, computer name second, monitor metadata third.
// Save remains the dialog's sole primary action. Use the native QPalette for
// light/dark contrast, 8/16/24 spacing, cosmetic strokes, and screen-space type.
class DesktopItem : public QGraphicsRectItem
{
public:
  DesktopItem(const Computer &computer, int index, const QPalette &palette)
      : QGraphicsRectItem(QRectF(QPointF(), computer.desktopBounds().size())),
        m_computer(computer),
        m_palette(palette)
  {
    setData(0, index);
    setPen(Qt::NoPen);
    setFlags(ItemIsMovable | ItemIsSelectable);
    setCursor(Qt::OpenHandCursor);
    setToolTip(
        QObject::tr("%1\n%2 display(s)\nDouble click to edit. Delete to remove.")
            .arg(computer.name())
            .arg(computer.displays().size())
    );
  }
  QPainterPath shape() const override
  {
    QPainterPath path;
    path.addRect(rect());
    return path;
  }
  void paint(QPainter *painter, const QStyleOptionGraphicsItem *, QWidget *) override
  {
    const qreal scale = std::max(qreal(0.001), painter->worldTransform().m11());
    const auto stroke = isSelected() ? m_palette.color(QPalette::Highlight) : m_palette.color(QPalette::Mid);
    painter->setRenderHint(QPainter::Antialiasing);
    auto displays = m_computer.displays();
    if (displays.isEmpty())
      displays.append({QString(), m_computer.desktopBounds(), true});
    int number = 0;
    for (const auto &display : displays) {
      const QRectF area = display.geometry.translated(-m_computer.desktopBounds().topLeft());
      QPen pen(stroke, isSelected() ? 2 : 1);
      pen.setCosmetic(true);
      painter->setPen(pen);
      painter->setBrush(m_palette.brush(isSelected() ? QPalette::AlternateBase : QPalette::Base));
      painter->drawRoundedRect(area.adjusted(1 / scale, 1 / scale, -1 / scale, -1 / scale), 8 / scale, 8 / scale);
      painter->save();
      painter->translate(area.topLeft());
      painter->scale(1 / scale, 1 / scale);
      const QSizeF size = area.size() * scale;
      painter->setClipRect(QRectF(QPointF(), size).adjusted(4, 4, -4, -4));
      auto font = QApplication::font();
      const QFontMetrics metrics(font);
      const qreal lineHeight = metrics.height();
      const qreal textWidth = std::max(qreal(0), size.width() - 16);
      painter->setPen(m_palette.color(QPalette::Text));
      const QString heading = QString::number(++number) + (display.primary ? QObject::tr(" · Primary") : QString());
      // Labels stay in screen coordinates. At small zoom levels show only the
      // computer name; never draw several fixed-height lines on top of it.
      if (textWidth > 0 && size.height() >= lineHeight + 12) {
        if (size.height() >= 3 * lineHeight + 32) {
          font.setBold(true);
          painter->setFont(font);
          painter->drawText(
              QRectF(8, 8, textWidth, lineHeight), Qt::AlignCenter,
              QFontMetrics(font).elidedText(heading, Qt::ElideRight, int(textWidth))
          );
          font.setBold(false);
          painter->setFont(font);
          const auto detail = m_computer.displays().isEmpty()
                                  ? QObject::tr("Awaiting display information")
                                  : QString("%1 × %2").arg(display.geometry.width()).arg(display.geometry.height());
          painter->drawText(
              QRectF(8, size.height() - lineHeight - 8, textWidth, lineHeight), Qt::AlignCenter,
              metrics.elidedText(detail, Qt::ElideRight, int(textWidth))
          );
        }
        painter->setFont(font);
        painter->drawText(
            QRectF(8, (size.height() - lineHeight) / 2, textWidth, lineHeight), Qt::AlignCenter,
            metrics.elidedText(m_computer.name(), Qt::ElideMiddle, int(textWidth))
        );
      }
      painter->restore();
    }
  }

private:
  Computer m_computer;
  QPalette m_palette;
};
} // namespace

ComputerSetupView::ComputerSetupView(QWidget *parent) : QGraphicsView(parent)
{
  setScene(new QGraphicsScene(this));
  setAcceptDrops(true);
  setDragMode(ScrollHandDrag);
  setRenderHint(QPainter::Antialiasing);
  setTransformationAnchor(AnchorUnderMouse);
  setBackgroundBrush(palette().brush(QPalette::Window));
  setAccessibleName(tr("Display layout"));
  setAccessibleDescription(
      tr("Drag computers to align their display edges. Use arrow keys to move, Delete to remove, "
         "and the mouse wheel to zoom.")
  );
}

void ComputerSetupView::setModel(QAbstractItemModel *newModel)
{
  auto *setupModel = qobject_cast<ComputerSetupModel *>(newModel);
  if (m_model != setupModel) {
    if (m_model)
      disconnect(m_model, nullptr, this, nullptr);
    m_model = setupModel;
    if (m_model)
      connect(m_model, &ComputerSetupModel::computersChanged, this, &ComputerSetupView::reset);
  }
  reset();
}

void ComputerSetupView::reset()
{
  if (m_draggedComputer >= 0) {
    m_rebuildPending = true;
    return;
  }
  rebuild();
}

void ComputerSetupView::rebuild()
{
  QSet<int> selected;
  for (auto *item : scene()->selectedItems())
    selected.insert(item->data(0).toInt());
  scene()->clear();
  m_items.clear();
  if (!m_model)
    return;
  // Old grids migrate visually without enabling the new link generator until
  // the first layout edit. No changes are committed just by opening the dialog.
  QVector<qreal> widths(m_model->columnCount(), 0), heights(m_model->rowCount(), 0);
  for (int i = 0; i < m_model->computers().size(); ++i) {
    const auto &computer = m_model->computers()[i];
    if (computer.isNull())
      continue;
    widths[i % widths.size()] = std::max(widths[i % widths.size()], computer.desktopBounds().width());
    heights[i / widths.size()] = std::max(heights[i / widths.size()], computer.desktopBounds().height());
  }
  for (int i = 0; i < m_model->computers().size(); ++i) {
    const auto &computer = m_model->computers()[i];
    if (computer.isNull())
      continue;
    auto *item = new DesktopItem(computer, i, palette());
    QPointF position = computer.layoutPosition();
    if (!computer.hasLayoutPosition()) {
      position = {};
      for (int c = 0; c < i % widths.size(); ++c)
        position.rx() += widths[c];
      for (int row = 0; row < i / widths.size(); ++row)
        position.ry() += heights[row];
      // A newly discovered computer has no canvas position. Place it outside
      // an existing canvas instead of covering a previously placed computer.
      bool canvasExists = false;
      qreal right = 0;
      for (const auto &existing : m_model->computers()) {
        if (!existing.isNull() && existing.hasLayoutPosition()) {
          canvasExists = true;
          right = std::max(right, existing.layoutRect().right());
        }
      }
      if (canvasExists) {
        for (auto *placed : m_items)
          right = std::max(right, placed->sceneBoundingRect().right());
        position = QPointF(right, 0);
      }
    }
    item->setPos(position);
    scene()->addItem(item);
    item->setSelected(selected.contains(i));
    m_items[i] = item;
  }
  auto bounds = scene()->itemsBoundingRect();
  scene()->setSceneRect(bounds.adjusted(-2000, -2000, 2000, 2000));
  if (!m_fitted)
    fitLayout();
}

void ComputerSetupView::fitLayout()
{
  if (m_items.isEmpty())
    return;
  fitInView(scene()->itemsBoundingRect().adjusted(-160, -160, 160, 160), Qt::KeepAspectRatio);
  m_fitted = true;
}
void ComputerSetupView::resizeEvent(QResizeEvent *event)
{
  QGraphicsView::resizeEvent(event);
  fitLayout();
}
void ComputerSetupView::wheelEvent(QWheelEvent *event)
{
  const qreal factor = std::pow(1.0015, event->angleDelta().y());
  const qreal next = transform().m11() * factor;
  if (next >= 0.015 && next <= 2)
    scale(factor, factor);
  event->accept();
}
int ComputerSetupView::computerAt(QPoint point) const
{
  auto *item = itemAt(point);
  return item ? item->data(0).toInt() : -1;
}
void ComputerSetupView::mousePressEvent(QMouseEvent *event)
{
  m_pressPosition = event->pos();
  m_draggedComputer = event->button() == Qt::LeftButton ? computerAt(event->pos()) : -1;
  if (m_draggedComputer >= 0)
    m_originalPosition = m_items[m_draggedComputer]->pos();
  QGraphicsView::mousePressEvent(event);
}
void ComputerSetupView::mouseMoveEvent(QMouseEvent *event)
{
  if (m_draggedComputer >= 0 && !viewport()->rect().contains(event->pos())) {
    const int index = m_draggedComputer;
    m_draggedComputer = -1;
    m_items[index]->setPos(m_originalPosition);
    QMimeData *data =
        m_model->mimeData({m_model->index(index / m_model->columnCount(), index % m_model->columnCount())});
    QDrag drag(this);
    drag.setMimeData(data);
    drag.setPixmap(m_model->computers()[index].pixmap());
    if (drag.exec(Qt::MoveAction) == Qt::MoveAction) {
      for (auto it = m_items.cbegin(); it != m_items.cend(); ++it)
        m_model->computers()[it.key()].setLayoutPosition(it.value()->pos());
      m_model->computers()[index] = Computer();
      Q_EMIT computerRemoved();
      Q_EMIT layoutEdited();
      m_model->notifyComputersChanged();
    }
    reset();
    return;
  }
  QGraphicsView::mouseMoveEvent(event);
  if (m_draggedComputer < 0)
    return;
  auto *item = m_items[m_draggedComputer];
  QList<QRectF> others;
  for (auto it = m_items.cbegin(); it != m_items.cend(); ++it)
    if (it.key() != m_draggedComputer)
      others.append(it.value()->sceneBoundingRect());
  const auto candidate = QRectF(item->pos(), m_model->computers()[m_draggedComputer].desktopBounds().size());
  item->setPos(deskflow::gui::snapDesktop(candidate, others, 16 / transform().m11()));
}
void ComputerSetupView::persistPositions()
{
  for (auto it = m_items.cbegin(); it != m_items.cend(); ++it)
    m_model->computers()[it.key()].setLayoutPosition(it.value()->pos());
  Q_EMIT layoutEdited();
  m_model->notifyComputersChanged();
}
void ComputerSetupView::mouseReleaseEvent(QMouseEvent *event)
{
  QGraphicsView::mouseReleaseEvent(event);
  const int index = m_draggedComputer;
  m_draggedComputer = -1;
  if (index >= 0 && m_items[index]->pos() != m_originalPosition) {
    if (!isLayoutValid())
      m_items[index]->setPos(m_originalPosition);
    else
      persistPositions();
  }
  if (m_rebuildPending) {
    m_rebuildPending = false;
    reset();
  }
}
bool ComputerSetupView::isLayoutValid() const
{
  QList<deskflow::gui::LayoutComputer> computers;
  for (auto it = m_items.cbegin(); it != m_items.cend(); ++it)
    computers.append({QString::number(it.key()), it.value()->sceneBoundingRect(), {}});
  return !deskflow::gui::layoutOverlaps(computers);
}
void ComputerSetupView::mouseDoubleClickEvent(QMouseEvent *event)
{
  m_draggedComputer = -1;
  const int index = computerAt(event->pos());
  if (index < 0 || !m_model)
    return;
  ComputerSettingsDialog dialog(this, &m_model->computers()[index], &m_model->computers());
  dialog.exec();
  m_model->notifyComputersChanged();
}
void ComputerSetupView::removeSelected()
{
  if (scene()->selectedItems().isEmpty())
    return;
  for (auto it = m_items.cbegin(); it != m_items.cend(); ++it)
    m_model->computers()[it.key()].setLayoutPosition(it.value()->pos());
  for (auto *item : scene()->selectedItems()) {
    m_model->computers()[item->data(0).toInt()] = Computer();
  }
  Q_EMIT computerRemoved();
  Q_EMIT layoutEdited();
  m_model->notifyComputersChanged();
}
void ComputerSetupView::keyPressEvent(QKeyEvent *event)
{
  if (!m_model)
    return;
  if (event->key() == Qt::Key_Delete || event->key() == Qt::Key_Backspace) {
    removeSelected();
    return;
  }
  if (event->key() == Qt::Key_Home) {
    fitLayout();
    return;
  }
  QPointF delta;
  const qreal step = event->modifiers().testFlag(Qt::ShiftModifier) ? 100 : 10;
  switch (event->key()) {
  case Qt::Key_Left:
    delta.setX(-step);
    break;
  case Qt::Key_Right:
    delta.setX(step);
    break;
  case Qt::Key_Up:
    delta.setY(-step);
    break;
  case Qt::Key_Down:
    delta.setY(step);
    break;
  default:
    QGraphicsView::keyPressEvent(event);
    return;
  }
  for (auto *item : scene()->selectedItems())
    item->moveBy(delta.x(), delta.y());
  if (!isLayoutValid()) {
    for (auto *item : scene()->selectedItems())
      item->moveBy(-delta.x(), -delta.y());
  } else
    persistPositions();
}
void ComputerSetupView::dragEnterEvent(QDragEnterEvent *event)
{
  if (event->source() != this && event->mimeData()->hasFormat(ComputerSetupModel::mimeType()))
    event->acceptProposedAction();
  else
    event->ignore();
}
void ComputerSetupView::dragMoveEvent(QDragMoveEvent *event)
{
  if (m_model && !m_model->isFull() && event->source() != this &&
      event->mimeData()->hasFormat(ComputerSetupModel::mimeType()))
    event->acceptProposedAction();
  else
    event->ignore();
}
void ComputerSetupView::dropEvent(QDropEvent *event)
{
  if (!m_model || m_model->isFull() || event->source() == this ||
      !event->mimeData()->hasFormat(ComputerSetupModel::mimeType()))
    return;
  QByteArray bytes = event->mimeData()->data(ComputerSetupModel::mimeType());
  QDataStream stream(&bytes, QIODevice::ReadOnly);
  int col, row;
  Computer computer;
  stream >> col >> row >> computer;
  if (stream.status() != QDataStream::Ok || computer.isNull())
    return;
  const auto point = mapToScene(event->position().toPoint());
  const QRectF candidate(point, computer.desktopBounds().size());
  QList<QRectF> others;
  for (auto *item : m_items)
    others.append(item->sceneBoundingRect());
  const auto position = deskflow::gui::snapDesktop(candidate, others, 16 / transform().m11());
  for (const auto &other : others)
    if (QRectF(position, candidate.size()).intersects(other))
      return;
  ComputerSettingsDialog dialog(this, &computer, &m_model->computers());
  if (dialog.exec() != QDialog::Accepted)
    return;
  for (auto it = m_items.cbegin(); it != m_items.cend(); ++it)
    m_model->computers()[it.key()].setLayoutPosition(it.value()->pos());
  computer.setLayoutPosition(position);
  m_model->addComputer(computer);
  event->acceptProposedAction();
  Q_EMIT layoutEdited();
}
