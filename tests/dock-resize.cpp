// SPDX-License-Identifier: GPL-2.0-only

#include "../src/preview-layout.hpp"
#include <QApplication>
#include <QMouseEvent>
#include <QVBoxLayout>
#include <cstdio>

static void settle()
{
	for (int i = 0; i < 8; ++i)
		QApplication::processEvents();
}

static void drag(QMainWindow &window, QPoint start, QPoint offset)
{
	auto send = [&](QEvent::Type type, QPoint pos, Qt::MouseButton button, Qt::MouseButtons buttons) {
		QMouseEvent event(type, QPointF(pos), QPointF(window.mapToGlobal(pos)), button, buttons,
				  Qt::NoModifier);
		QApplication::sendEvent(&window, &event);
		settle();
	};
	send(QEvent::MouseButtonPress, start, Qt::LeftButton, Qt::LeftButton);
	send(QEvent::MouseMove, start + offset, Qt::NoButton, Qt::LeftButton);
	send(QEvent::MouseButtonRelease, start + offset, Qt::LeftButton, Qt::NoButton);
}

int main(int argc, char **argv)
{
	QApplication app(argc, argv);
	QMainWindow window;
	window.setAnimated(false);
	auto *center = new QWidget;
	auto *box = new QVBoxLayout(center);
	auto *preview = new QWidget;
	preview->setMinimumSize(250, 150);
	box->addWidget(preview);
	window.setCentralWidget(center);
	auto dock = [&](Qt::DockWidgetArea area) {
		auto *panel = new QDockWidget(&window);
		panel->setMinimumSize(120, 100);
		window.addDockWidget(area, panel);
		return panel;
	};
	auto *left = dock(Qt::LeftDockWidgetArea);
	auto *right = dock(Qt::RightDockWidgetArea);
	auto *bottom = dock(Qt::BottomDockWidgetArea);
	window.resize(960, 900);
	window.show();
	settle();
	const auto policy = center->sizePolicy();
	const auto minimum = center->minimumSize();
	const auto maximum = center->maximumSize();
	PreviewLayout layout(&window, center);
	layout.setVisible(false);
	settle();
	window.resizeDocks({bottom}, {420}, Qt::Vertical);
	settle();
	auto moveLine = [&](int dy) {
		const int before = bottom->y();
		drag(window, QPoint(100, before - 1), QPoint(0, dy));
		std::printf("horizontal separator: %d -> %d (delta %d)\n", before, bottom->y(), dy);
		return bottom->y() == before + dy;
	};
	if (!center->isHidden() || right->x() - left->width() > 20)
		return 1;
	if (!moveLine(60) || !moveLine(-60))
		return 2;
	const int x = left->width();
	drag(window, QPoint(x, 100), QPoint(40, 0));
	std::printf("vertical separator: %d -> %d\n", x, left->width());
	if (left->width() != x + 40)
		return 3;
	layout.setVisible(true);
	settle();
	if (!center->isVisible() || center->sizePolicy() != policy || center->minimumSize() != minimum ||
	    center->maximumSize() != maximum || box->sizeConstraint() != QLayout::SetDefaultConstraint)
		return 4;
	layout.setVisible(false);
	left->hide();
	right->hide();
	settle();
	if (center->sizePolicy() != policy || !center->isHidden())
		return 5;
	left->show();
	right->show();
	settle();
	if (!moveLine(40))
		return 6;
	return 0;
}
