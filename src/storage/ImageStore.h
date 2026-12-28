#pragma once

#include <QImage>
#include <QUrl>

namespace ImageStore {
// Return an entry-relative path on success and leave the source untouched.
QString copy(const QUrl &base, const QUrl &source, QString &error);
QString paste(const QUrl &base, const QImage &image, QString &error);
}
