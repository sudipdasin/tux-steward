// SPDX-License-Identifier: GPL-3.0-or-later
#include "syspulse/toolbox.hpp"
#include <QApplication>
#include <QFile>
#include <QFileInfo>
#include <QJsonArray>
#include <QJsonDocument>
#include <QMessageBox>
#include <QPlainTextEdit>
#include <QPushButton>
#include <QSet>
#include <QTableWidget>
#include <QTemporaryDir>
#include <QTimer>
#include <iostream>
#include <stdexcept>

namespace {
int checks = 0;
void require(bool value, const char* message) {
    ++checks;
    if (!value) throw std::runtime_error(message);
}
const QStringList imported = {
    "cpu-details", "swap-details", "vm-tuning", "memory-pressure", "io-pressure",
    "hugepage-status", "mglru-status", "disk-queue", "disk-inodes", "disk-io",
    "process-io", "deleted-open-files", "usb-topology", "brave-package",
    "held-packages", "brave-updater-units", "brave-policy-files", "hdd-standby-state",
    "input-kernel", "keyboard-boot", "screenshot-bindings", "compositor-status"
};
const QStringList helpers = {
    "lscpu", "swapon", "sysctl", "cat", "lsblk", "df", "iostat", "pidstat",
    "lsof", "lsusb", "dpkg-query", "apt-mark", "systemctl", "find", "xfconf-query"
};
}

int main(int argc, char** argv) {
    // Fixture programs use the real argument-vector runner, never a shell.
    const auto basename = QFileInfo(QString::fromLocal8Bit(argv[0])).fileName();
    if (helpers.contains(basename) && qEnvironmentVariableIsSet("SYSPULSE_SOURCE_FIXTURE")) {
        QCoreApplication app(argc, argv);
        if (qEnvironmentVariableIsSet("SYSPULSE_SOURCE_FAIL")) {
            std::cerr << "fixture permission or unsupported-interface failure\n";
            return 23;
        }
        const auto data = QJsonDocument(QJsonArray::fromStringList(app.arguments().mid(1))).toJson(QJsonDocument::Compact);
        std::cout << data.constData();
        return 0;
    }
    if (argc == 2 && QString::fromLocal8Bit(argv[1]) == "--live") {
        QCoreApplication app(argc, argv);
        QJsonArray observations;
        for (const auto& id : imported) {
            const auto& tool = tux::action(id);
            QJsonObject record{{"id", id}};
            const auto problem = tux::unavailable(tool);
            if (!problem.isEmpty()) {
                record.insert("state", "dependency-unavailable");
                record.insert("reason", problem);
            } else {
                try {
                    const auto result = tux::execute(id, false, 10000);
                    record.insert("state", result.code == 0 ? "completed" : "needs-attention");
                    record.insert("code", result.code);
                    record.insert("seconds", result.seconds);
                    record.insert("output_bytes", result.output.size());
                    record.insert("truncated", result.truncated);
                    // Preserve outcomes without exporting raw guest details.
                } catch (const std::exception&) {
                    record.insert("state", "could-not-start");
                }
            }
            observations.append(record);
        }
        std::cout << QJsonDocument(observations).toJson(QJsonDocument::Indented).constData();
        return 0; // This observation receipt does not assert that every tool passed.
    }
    QApplication app(argc, argv);
    try {
        QSet<QString> oldIds;
        for (const auto& id : QStringList{
                 "storage", "devices", "mounts", "trim-check", "trim", "failed", "kernel", "journal",
                 "journal-size", "apt-preview", "apt-clean", "journal-prune", "timers", "user-timers",
                 "trim-enable", "memory", "zram", "power", "compositor-on", "compositor-off", "input",
                 "wine", "lutris", "vulkan", "arch", "network-links", "network-addresses", "network-routes",
                 "firewall-status", "available-updates", "package-audit", "desktop-channels",
                 "filesystem-config", "session-state", "boot-time"}) oldIds.insert(id);
        for (const auto& id : oldIds) require(tux::action(id).id == id, "inherited tools remain addressable");
        require(tux::actions().size() == oldIds.size() + imported.size(), "the integration only appends the reviewed additions");

        int executions = 0;
        syspulse::ToolboxPage page({}, false, [&executions](const QString&, tux::Output, const std::atomic_bool*) {
            ++executions;
            return tux::Result{};
        });
        auto* table = page.findChild<QTableWidget*>("toolboxTools");
        auto* run = page.findChild<QPushButton*>("toolboxRun");
        auto* preview = page.findChild<QPlainTextEdit*>("toolboxCommand");
        require(table && run && preview, "the existing reviewed toolbox exposes the additions");
        for (const auto& id : imported) {
            const auto& tool = tux::action(id);
            require(!tool.changes && !tool.admin && !tool.x11, "new diagnostics require neither mutation nor privilege nor X11 device control");
            require(!oldIds.contains(id), "source identifiers cannot replace inherited tools");
            require(!QStringList{"sh", "bash", "sudo", "pkexec", "pkill", "hdparm", "fsck"}.contains(tool.command.first()),
                    "legacy shell, global process cleanup, disk control and repair commands are not imported");
            if (tool.command.first() == "sysctl") {
                for (const auto& arg : tool.command.mid(1))
                    require(!arg.startsWith('-') && !arg.contains('='), "sysctl receives read-only keys, never load or write options");
            }
            if (tool.command.first() == "xfconf-query")
                require(!tool.command.contains("-s") && !tool.command.contains("--set") &&
                        !tool.command.contains("--reset") && !tool.command.contains("--create"),
                        "shortcut and compositor inspection cannot mutate desktop settings");
            if (tool.command.first() == "find")
                require(!tool.command.contains("-exec") && !tool.command.contains("-delete") && !tool.command.contains("-L"),
                        "policy discovery cannot execute, delete or follow symlink targets");
            int row = -1;
            for (int index = 0; index < table->rowCount(); ++index)
                if (tux::actions()[table->item(index, 0)->data(Qt::UserRole).toInt()].id == id) row = index;
            require(row >= 0, "every addition is reachable in the reviewed toolbox");
            table->setCurrentCell(row, 0);
            require(run->isEnabled() && preview->toPlainText() == tux::preview(tool.command), "selection previews the exact argument vector");
            bool cancelled = false;
            QTimer::singleShot(0, [&cancelled] {
                for (auto* widget : QApplication::topLevelWidgets()) {
                    if (widget->objectName() != "toolboxReview") continue;
                    auto* dialog = qobject_cast<QMessageBox*>(widget);
                    if (!dialog) continue;
                    cancelled = dialog->defaultButton() == dialog->button(QMessageBox::Cancel);
                    dialog->done(QMessageBox::Cancel);
                }
            });
            run->click();
            require(cancelled && executions == 0 && !page.isBusy(), "each new tool preserves default-Cancel review without executing on inspection");
        }

        QTemporaryDir directory;
        require(directory.isValid(), "private helper fixture directory");
        for (const auto& helper : helpers)
            require(QFile::copy(app.applicationFilePath(), directory.filePath(helper)), "install an executable fixture without shell wrappers");
        const auto path = qgetenv("PATH");
        qputenv("PATH", directory.path().toUtf8());
        qputenv("SYSPULSE_SOURCE_FIXTURE", "1");
        QVector<tux::Result> results;
        for (const auto& id : imported) {
            const auto& tool = tux::action(id);
            if(tool.native) continue; // Native readers have independent kernel/fixture/CLI tests.
            require(tux::unavailable(tool).isEmpty(), "availability detects each optional helper");
            const auto result = tux::execute(id, false, 5000);
            require(result.code == 0 && result.action == tool.title && result.command == tool.command,
                    "the runner retains actual exit, action and command identity");
            require(QJsonDocument::fromJson(result.output).array() == QJsonArray::fromStringList(tool.command.mid(1)),
                    "wildcards, package placeholders and newlines reach the program literally");
            results.append(result);
        }
        qputenv("SYSPULSE_SOURCE_FAIL", "1");
        const auto failure = tux::execute("brave-package", false, 5000);
        require(failure.code == 23 && failure.output.contains("unsupported-interface"), "permission and unsupported-interface errors remain failures");
        qunsetenv("SYSPULSE_SOURCE_FAIL");
        std::atomic_bool cancelled{true};
        const auto stopped = tux::execute("disk-io", false, 5000, {}, &cancelled);
        require(stopped.cancelled && stopped.code == 130, "sampling diagnostics honor cancellation");
        require(QFile::remove(directory.filePath("dpkg-query")), "remove optional fixture helper");
        require(tux::unavailable(tux::action("brave-package")).contains("Missing dependency: dpkg-query"),
                "missing external package tools are reported without installing anything");
        bool rejected = false;
        try { tux::execute("brave-package", false, 5000); } catch (const std::exception&) { rejected = true; }
        require(rejected, "missing dependencies cannot manufacture a successful outcome");
        qputenv("PATH", path);
        qunsetenv("SYSPULSE_SOURCE_FIXTURE");
        const auto summary = QJsonDocument(tux::sessionReport(results)).toJson();
        require(!summary.contains("/proc/") && !summary.contains("/etc/brave/") && !summary.contains("--showformat") &&
                !summary.contains("command") && !summary.contains("output"), "new detailed output and commands cannot leak through summary export");
        require(tux::sessionReport(results).value("results").toArray().size() == imported.size()-15, "every external source result is supported by the summary allowlist");
        std::cout << checks << " source integration, literal argument, review, privacy and failure checks passed\n";
    } catch (const std::exception& error) {
        std::cerr << error.what() << '\n';
        return 1;
    }
}
