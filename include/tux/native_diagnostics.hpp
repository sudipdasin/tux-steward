// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
#include <QJsonObject>
#include <QStringList>
#include <atomic>
namespace tux::native {
// Roots are explicit fixture injection for C++ tests, never CLI/environment inputs.
struct Roots { QString proc="/proc", sys="/sys", etc="/etc"; };
struct Report {
    QString id, state="complete";
    QJsonObject data;
    QStringList notes;
    int code=0;
    QJsonObject json() const;
};
QStringList ids();
bool supports(const QString& id);
Report inspect(const QString& id, const Roots& roots={}, int sampleMs=1000,
               const std::atomic_bool* cancel=nullptr);
QJsonObject parsePressure(const QByteArray& bytes); // rejects malformed/incomplete observations
}
