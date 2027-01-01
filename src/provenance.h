#pragma once
#include <QObject>
#include <functional>
class QNetworkAccessManager;
struct Release;

// Match the locally reconstructed manifest against the release workflow's
// authenticated result. The workflow verifies the Sigstore bundles with gh.
void verifyOrigin(QObject *owner, QNetworkAccessManager *network, const Release &release,
                  std::function<void(bool)> done);
