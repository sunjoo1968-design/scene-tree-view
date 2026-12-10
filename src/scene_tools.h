// SPDX-License-Identifier: GPL-2.0-or-later

#pragma once

#include <obs.hpp>

class QMenu;
class QString;

class SceneTools {
public:
	// Use on the frontend thread. Keep this instance alive while the menu is open.
	void addFilterClipboardActions(QMenu &menu, const QString &uuid, bool locked);
	void addMenuActions(QMenu &menu, const QString &uuid, bool locked);
	// Clear the weak filter source when the scene collection is invalidated.
	void clearClipboard();

private:
	OBSWeakSourceAutoRelease copiedFilters_;
};
