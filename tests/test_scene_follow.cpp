// SPDX-License-Identifier: GPL-2.0-or-later
#include "../src/scene_follow.h"
#include <QApplication>
#include <QScrollBar>
#include <QStandardItemModel>
#include <cstdio>

#define CHECK(x) do { if (!(x)) { std::fprintf(stderr, "FAIL line %d: %s\n", __LINE__, #x); return 1; } } while (0)

int main(int argc, char **argv)
{
	QApplication app(argc, argv);
	CHECK(SceneFollow::target("B", "B", "A", "A") == "B");
	CHECK(SceneFollow::target("A", "C", "A", "B") == "C");
	CHECK(SceneFollow::target("D", "C", "A", "C") == "D");
	CHECK(SceneFollow::target("D", "C", "D", "C").isEmpty());
	QStandardItemModel model;
	QTreeView tree;
	tree.setHeaderHidden(true);
	tree.setSelectionMode(QAbstractItemView::ExtendedSelection);
	tree.setModel(&model);
	tree.resize(340, 180);
	for (int i = 0; i < 300; ++i)
		model.appendRow(new QStandardItem(QString::number(i)));
	auto *outer = model.item(200);
	auto *middle = new QStandardItem("middle");
	auto *inner = new QStandardItem("inner");
	auto *scene = new QStandardItem("target");
	outer->appendRow(middle);
	middle->appendRow(inner);
	inner->appendRow(scene);
	model.item(35)->appendRow(new QStandardItem("other"));
	tree.show();
	app.processEvents();
	int switches = 0, writes = 0;
	auto *selection = tree.selectionModel();
	QObject::connect(selection, &QItemSelectionModel::currentChanged, [&] { ++switches; });
	QObject::connect(&tree, &QTreeView::expanded, [&] { ++writes; });
	auto visible = [&](const QModelIndex &index) {
		app.processEvents();
		const auto rect = tree.visualRect(index);
		return !rect.isEmpty() && rect.top() >= 0 && rect.bottom() < tree.viewport()->height();
	};
	for (auto mode : {QAbstractItemView::ScrollPerItem, QAbstractItemView::ScrollPerPixel}) {
		tree.setVerticalScrollMode(mode);
		tree.collapseAll();
		tree.scrollToTop();
		{
			const QSignalBlocker block(selection);
			selection->setCurrentIndex(scene->index(), QItemSelectionModel::ClearAndSelect | QItemSelectionModel::Rows);
		}
		CHECK(!visible(scene->index()));
		CHECK(SceneFollow::reveal(tree, scene->index()));
		CHECK(tree.isExpanded(outer->index()) && tree.isExpanded(middle->index()) && tree.isExpanded(inner->index()));
		CHECK(!tree.isExpanded(model.index(35, 0)));
		CHECK(visible(scene->index()));
		int pos = tree.verticalScrollBar()->value();
		CHECK(SceneFollow::reveal(tree, inner->index()));
		CHECK(tree.verticalScrollBar()->value() == pos);
		selection->select(model.index(12, 0), QItemSelectionModel::Select | QItemSelectionModel::Rows);
		const auto rows = selection->selectedRows();
		for (int i : {299, 0, 180, 10, 280}) {
			CHECK(SceneFollow::reveal(tree, model.index(i, 0)));
			CHECK(visible(model.index(i, 0)));
		}
		CHECK(selection->selectedRows() == rows);
		CHECK(selection->currentIndex() == scene->index());
		CHECK(switches == 0 && writes == 0);
	}
	QPersistentModelIndex stale(scene->index());
	model.clear();
	CHECK(!SceneFollow::reveal(tree, stale));
	return 0;
}
