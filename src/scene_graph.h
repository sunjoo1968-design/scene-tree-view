// SPDX-License-Identifier: GPL-2.0-or-later
#pragma once
#include <QHash>
#include <QSet>
#include <QStringList>

struct SceneGraph {
 QHash<QString, QString> names;
 QHash<QString, QSet<QString>> parents;
 QSet<QString> scenes, inputs;
 QHash<QString, QStringList> paths;

 QStringList affected(const QString &id) const {
  QSet<QString> seen{id};
  QStringList queue{id}, result;
  for (qsizetype i=0; i<queue.size(); ++i) {
   for (const auto &parent : parents.value(queue.at(i))) {
    if (seen.contains(parent)) continue;
    seen.insert(parent);
    queue.append(parent);
    if (scenes.contains(parent)) result.append(names.value(parent));
   }
  }
  result.sort(Qt::CaseInsensitive);
  return result;
 }
 bool unused(const QString &id) const {
  return inputs.contains(id) && parents.value(id).isEmpty();
 }
};
