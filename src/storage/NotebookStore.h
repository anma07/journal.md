#pragma once

#include "core/Notebook.h"

namespace NotebookStore {
QUrl defaultParent();
QString load(const QUrl &location, Notebook &result);
QString create(const QUrl &parent, QString name, QColor tint, Notebook &result);
QString update(Notebook &notebook, QString name, QColor tint);
}
