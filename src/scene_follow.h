// SPDX-License-Identifier: GPL-2.0-or-later
#pragma once

#include <QSignalBlocker>
#include <QTreeView>

namespace SceneFollow {
// Preview is the editable scene in Studio Mode. Also follow a program-only CUT.
inline QString target(const QString &program, const QString &active, const QString &oldProgram,
                      const QString &oldActive)
{
	if (!active.isEmpty() && active != oldActive)
		return active;
	if (!program.isEmpty() && program != oldProgram)
		return program;
	return {};
}

inline bool reveal(QTreeView &tree, const QModelIndex &index)
{
	if (!index.isValid() || index.model() != tree.model())
		return false;

	// Expand only the ancestor chain, without persisting a change to the user's layout.
	const QSignalBlocker blockView(&tree);
	const QSignalBlocker blockSelection(tree.selectionModel());
	QList<QModelIndex> ancestors;
	for (auto parent = index.parent(); parent.isValid(); parent = parent.parent())
		ancestors.prepend(parent);
	for (const auto &parent : ancestors)
		if (!tree.isExpanded(parent))
			tree.expand(parent);

	const QRect row = tree.visualRect(index);
	const QRect viewport = tree.viewport()->rect();
	if (row.isEmpty() || row.top() < viewport.top() || row.bottom() > viewport.bottom())
		tree.scrollTo(index, QAbstractItemView::PositionAtCenter);
	return true;
}
} // namespace SceneFollow
