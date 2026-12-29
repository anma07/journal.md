#pragma once

#include "core/Notebook.h"

namespace NotebookArchive {
QString write(const QUrl &location, const QUrl &destination);
QString read(const QUrl &source, const QUrl &parent, Notebook &result);
}
