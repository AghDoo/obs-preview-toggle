// SPDX-License-Identifier: GPL-2.0-only

#pragma once

#include <QDockWidget>
#include <QEvent>
#include <QLayout>
#include <QMainWindow>
#include <QPointer>

class PreviewLayout final : public QObject {
public:
	PreviewLayout(QMainWindow *window, QWidget *widget) : mainWindow(window), center(widget) {}

	~PreviewLayout() override
	{
		if (hidden)
			setVisible(true);
	}

	void setVisible(bool visible)
	{
		if (!mainWindow || !center)
			return;
		if (visible) {
			mainWindow->removeEventFilter(this);
			hidden = false;
			restore();
			center->show();
		} else if (!hidden) {
			hidden = true;
			updateGeometry();
			center->hide();
			mainWindow->installEventFilter(this);
		}
	}

private:
	bool eventFilter(QObject *object, QEvent *event) override
	{
		if (object == mainWindow && event->type() == QEvent::LayoutRequest && hidden && center)
			updateGeometry();
		return false;
	}

	void updateGeometry()
	{
		Qt::DockWidgetAreas areas;
		const auto docks = mainWindow->findChildren<QDockWidget *>(QString(), Qt::FindDirectChildrenOnly);
		for (auto *dock : docks) {
			if (!dock->isHidden() && !dock->isFloating())
				areas |= mainWindow->dockWidgetArea(dock);
		}

		// 純上下排列時完全收起中央區域，避免留下空白。
		if (!(areas & (Qt::LeftDockWidgetArea | Qt::RightDockWidgetArea)) ||
		    !(areas & (Qt::TopDockWidgetArea | Qt::BottomDockWidgetArea))) {
			restore();
			return;
		}
		if (retained)
			return;

		// Qt 會將空白中央區域的最大高度設為零，導致水平分隔線無法往下拖動。
		// 讓隱藏的元件繼續參與高度計算，但不佔用左右停駐區的寬度。
		retained = true;
		policy = center->sizePolicy();
		minimum = center->minimumSize();
		maximumWidth = center->maximumWidth();
		if (auto *layout = center->layout()) {
			constraint = layout->sizeConstraint();
			layout->setSizeConstraint(QLayout::SetNoConstraint);
		}
		auto collapsed = policy;
		collapsed.setRetainSizeWhenHidden(true);
		collapsed.setHorizontalPolicy(QSizePolicy::Ignored);
		collapsed.setVerticalPolicy(QSizePolicy::Ignored);
		center->setMinimumSize(0, 0);
		center->setMaximumWidth(0);
		center->setSizePolicy(collapsed);
	}

	void restore()
	{
		if (!retained)
			return;
		retained = false;
		center->setSizePolicy(policy);
		center->setMaximumWidth(maximumWidth);
		center->setMinimumSize(minimum);
		if (auto *layout = center->layout())
			layout->setSizeConstraint(constraint);
	}

	QPointer<QMainWindow> mainWindow;
	QPointer<QWidget> center;
	QSizePolicy policy;
	QSize minimum;
	int maximumWidth = 0;
	QLayout::SizeConstraint constraint = QLayout::SetDefaultConstraint;
	bool hidden = false;
	bool retained = false;
};
