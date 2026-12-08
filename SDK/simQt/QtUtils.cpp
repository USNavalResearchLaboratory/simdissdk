/* -*- mode: c++ -*- */
/****************************************************************************
 *****                                                                  *****
 *****                   Classification: UNCLASSIFIED                   *****
 *****                    Classified By:                                *****
 *****                    Declassify On:                                *****
 *****                                                                  *****
 ****************************************************************************
 *
 *
 * Developed by: Naval Research Laboratory, Tactical Electronic Warfare Div.
 *               EW Modeling & Simulation, Code 5773
 *               4555 Overlook Ave.
 *               Washington, D.C. 20375-5339
 *
 * License for source code is in accompanying LICENSE.txt file. If you did
 * not receive a LICENSE.txt with this code, email simdis@us.navy.mil.
 *
 * The U.S. Government retains all rights to use, duplicate, distribute,
 * disclose, or release this software.
 *
 */
#include <QApplication>
#include <QDialog>
#include <QHeaderView>
#include <QMainWindow>
#include <QScreen>
#ifdef _WIN32
#if QT_VERSION >= QT_VERSION_CHECK(6, 8, 0)
#include <QStyleHints>
#endif
#endif
#include <QTabBar>
#include <QTabWidget>
#include <QTreeView>
#include <QWidget>
#include "simQt/OverrideShortcut.h"
#include "simQt/QtUtils.h"

#if QT_VERSION < QT_VERSION_CHECK(5, 10, 0)
#include <QDesktopWidget>
#endif

namespace simQt {

QRect QtUtils::getAvailableScreenGeometry(const QWidget& widget, const QWidget* parent)
{
#if QT_VERSION < QT_VERSION_CHECK(5, 10, 0)
  return (parent ? QApplication::desktop()->availableGeometry(parent) : QApplication::desktop()->availableGeometry(&widget));
#else
  return (parent ? parent->screen()->availableGeometry() : QGuiApplication::primaryScreen()->availableGeometry());
#endif
}

void QtUtils::centerWidgetOnParent(QWidget& widget, const QWidget* parent)
{
  const auto& screenGeometry = getAvailableScreenGeometry(widget, parent);

  QPoint newPos;
  bool posFound = false;
  if (parent && parent->isVisible())
  {
    // make sure the parent center is visible in the current screen geometry
    const auto& centerPos = parent->mapToGlobal(parent->rect().center());
    if (screenGeometry.contains(centerPos))
    {
      newPos = centerPos - widget.rect().center();
      posFound = true;
    }
  }
  // could not center on parent, just center on the parent's screen
  if (!posFound)
    newPos = screenGeometry.center() - widget.rect().center();

  // make sure the upper left corner is onscreen
  if (newPos.y() < screenGeometry.top())
    newPos.setY(screenGeometry.top());
  if (newPos.x() < screenGeometry.left())
    newPos.setX(screenGeometry.left());

  // add padding for bottom check to ensure titlebar is visible
  if (newPos.y() > screenGeometry.bottom() - 30)
    newPos.setY(screenGeometry.bottom() - 30);

  widget.move(newPos);
}

bool QtUtils::isDarkTheme()
{
#ifdef _WIN32
#if QT_VERSION >= QT_VERSION_CHECK(6, 8, 0)
  return (qGuiApp->styleHints()->colorScheme() == Qt::ColorScheme::Dark);
#else
  return false;
#endif
#endif

  // Testing has shown QStyleHints::colorScheme() is unreliable on linux
  const QPalette palette = QApplication::palette();
  const QColor windowColor = palette.color(QPalette::Window);
  const QColor textColor = palette.color(QPalette::WindowText);

  // Compare lightness on the window and text if this looks like a standard theme (low saturation colors)
  const int maxSaturation = 50;
  const bool standardTheme = (windowColor.hsvSaturation() < maxSaturation && textColor.hsvSaturation() < maxSaturation);

  if (standardTheme)
  {
    // Guess a dark theme if the window color is darker than the text color
    return windowColor.lightness() < textColor.lightness();
  }

  // In a non-standard theme, assume dark theme if the window color is relatively dark
  return windowColor.lightness() < 80;
}

bool QtUtils::hasAccentColorProblems()
{
#ifndef _WIN32
  return false; // No known issues on linux
#endif
#if QT_VERSION < QT_VERSION_CHECK(6, 0, 0)
  return false; // No known issues in Qt5
#endif

  // Qt (at least in 6.10) has very poor coloration in the Windows theme. It grabs the
  // accent color for highlights. Accent should mainly be used for Window titles and accents,
  // but Qt uses it in many more places. This code detects problems with the color by
  // comparing the lightness of the highlight (i.e. accent) vs the light/dark mode values.
  // This attempts to avoid problems with light on light and dark on dark.

  QPalette palette = QApplication::palette();
  QColor highlightColor = palette.color(QPalette::Highlight);

  if (simQt::QtUtils::isDarkTheme())
    return (highlightColor.lightness() > LIGHTNESS_HIGH_THRESHOLD);
  else
    return (highlightColor.lightness() < LIGHTNESS_LOW_THRESHOLD);
}

QWidget* QtUtils::getMainWindowParent(QWidget* widget)
{
  if (!widget)
    return widget;

  // SIM-19177: When docking a QDockWidget that has spawned other dialogs, having them parented to the QDockWidget
  // causes odd behavior resulting in them being hidden behind the MainWindow and not closing when the application is exited.
  // However, if a modal dialog creates another dialog and the latter is parented to the MainWindow, then it becomes unusable
  // and is hidden behind the "parent" modal dialog.
  // These behavioral issues seem to stem from bugs in Qt6, so we're working around them and keeping our eye on it.
  for (QWidget* rv = dynamic_cast<QWidget*>(widget->parent()); rv != nullptr; rv = dynamic_cast<QWidget*>(rv->parent()))
  {
    if (auto dialog = dynamic_cast<QDialog*>(rv); dialog != nullptr && dialog->isModal())
      return rv;
    if (dynamic_cast<QMainWindow*>(rv) != nullptr)
      return rv;
  }
  return widget;
}

void QtUtils::addTabShortcuts(QTabWidget& tabs, QWidget& parentScope)
{
  // create a temporary QPointer, that can record when the tabs get destroyed
  QPointer<QTabWidget> tabWidget = &tabs;

  // Numbered Tabs (Ctrl + 1..9)
  for (int i = 0; i < 9; ++i)
  {
    const QKeySequence seq(Qt::CTRL | (Qt::Key_1 + i));
    OverrideShortcut* numShortcut = new OverrideShortcut(seq, &parentScope);
    QObject::connect(numShortcut, &OverrideShortcut::activated, &tabs, [tabWidget, i]() {
      if (tabWidget && i < tabWidget->count()) {
        tabWidget->setCurrentIndex(i);
      }
      });
  }

  // Next Tab (Ctrl + PageDown, Ctrl + Tab)
  const std::vector<QKeySequence> nextKeys = {
    QKeySequence(Qt::CTRL | Qt::Key_PageDown),
    QKeySequence(Qt::CTRL | Qt::Key_Tab)
  };
  OverrideShortcut* nextShortcut = new OverrideShortcut(nextKeys, &parentScope);
  QObject::connect(nextShortcut, &OverrideShortcut::activated, &tabs, [tabWidget]() {
    if (tabWidget && tabWidget->count() > 0)
    {
      const int nextIdx = (tabWidget->currentIndex() + 1) % tabWidget->count();
      tabWidget->setCurrentIndex(nextIdx);
    }
    });

  // Prev Tab (Ctrl + PageUp, Ctrl + Shift + Tab, Ctrl + Backtab)
  std::vector<QKeySequence> prevKeys = {
    QKeySequence(Qt::CTRL | Qt::Key_PageUp),
    QKeySequence(Qt::CTRL | Qt::SHIFT | Qt::Key_Tab),
    QKeySequence(Qt::CTRL | Qt::Key_Backtab)
  };
  OverrideShortcut* prevShortcut = new OverrideShortcut(prevKeys, &parentScope);
  QObject::connect(prevShortcut, &OverrideShortcut::activated, &tabs, [tabWidget]() {
    if (tabWidget && tabWidget->count() > 0)
    {
      const int count = tabWidget->count();
      const int prevIdx = (tabWidget->currentIndex() - 1 + count) % count;
      tabWidget->setCurrentIndex(prevIdx);
    }
    });
}

//////////////////////////////////////////////////////////////////////////////////////////

void TreeViewUtils::resetColumnOrder(QHeaderView& header)
{
  // Move every visual index to match its logical index
  const int numItems = header.count();
  for (int k = 0; k < numItems; ++k)
  {
    const int visIndex = header.visualIndex(k);
    if (visIndex != k)
      header.moveSection(visIndex, k);
  }
}

void TreeViewUtils::addTreeHeaderColumnActions(QHeaderView& header)
{
  // Resize all to contents
  QAction* resizeAllColumns = new QAction(QObject::tr("Size All Columns to Fit"), &header);
  QObject::connect(resizeAllColumns, &QAction::triggered, &header, [&header]() { header.resizeSections(QHeaderView::ResizeToContents); });

  // Reset column order
  QAction* resetColumnOrderAction = nullptr;
  if (header.sectionsMovable())
  {
    resetColumnOrderAction = new QAction(QObject::tr("Reset Column Order"), &header);
    // Initialize the enabled/disabled state of order action
    resetColumnOrderAction->setDisabled(true);
    for (int k = 0; k < header.count(); ++k)
    {
      if (header.visualIndex(k) != k)
      {
        resetColumnOrderAction->setEnabled(true);
        break;
      }
    }

    QObject::connect(resetColumnOrderAction, &QAction::triggered, &header, [&header, resetColumnOrderAction]() {
      TreeViewUtils::resetColumnOrder(header);
      resetColumnOrderAction->setEnabled(false);
      });
    QObject::connect(&header, &QHeaderView::sectionMoved, resetColumnOrderAction, [resetColumnOrderAction]() { resetColumnOrderAction->setEnabled(true); });
  }

  // Add right-click menu items to the event tree's header
  header.setContextMenuPolicy(Qt::ActionsContextMenu);
  header.addAction(resizeAllColumns);
  if (resetColumnOrderAction)
    header.addAction(resetColumnOrderAction);
}

void TreeViewUtils::addToggleVisibilityActions(QTreeView& treeView)
{
  QHeaderView* header = treeView.header();
  QAbstractItemModel* dataModel = treeView.model();
  if (!header || !dataModel)
    return;

  const int numColumns = header->count();
  if (numColumns == 0)
    return;

  // Add a separator
  QAction* separator = new QAction(&treeView);
  separator->setSeparator(true);
  header->addAction(separator);

  for (int k = 0; k < numColumns; ++k)
  {
    QAction* hideColumnAction = new QAction(dataModel->headerData(k, Qt::Horizontal, Qt::DisplayRole).toString(), &treeView);
    hideColumnAction->setCheckable(true);
    hideColumnAction->setChecked(!treeView.isColumnHidden(k));
    QObject::connect(hideColumnAction, &QAction::triggered, &treeView, [k, &treeView](bool isChecked) { treeView.setColumnHidden(k, !isChecked); });
    header->addAction(hideColumnAction);
  }
}

}
