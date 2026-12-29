#pragma once
#include <QTemporaryDir>
#include <memory>

namespace UpdateFiles {
struct Cleanup {
    void operator()(QTemporaryDir *job) const;
};
using Job = std::unique_ptr<QTemporaryDir, Cleanup>;
Job create(const QString &folder);
bool clean(const QString &folder);
} // namespace UpdateFiles
