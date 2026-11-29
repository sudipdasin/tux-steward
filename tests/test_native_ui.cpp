// SPDX-License-Identifier: GPL-3.0-or-later
#include "syspulse/toolbox.hpp"
#include "tux/health_dialog.hpp"
#include <QApplication>
#include <QElapsedTimer>
#include <QJsonArray>
#include <QJsonDocument>
#include <QComboBox>
#include <QLabel>
#include <QMessageBox>
#include <QPlainTextEdit>
#include <QPushButton>
#include <QTableWidget>
#include <QThread>
#include <QTimer>
#include <iostream>
#include <stdexcept>
namespace {
int checks=0;
void require(bool c,const char* m){++checks;if(!c)throw std::runtime_error(m);}
void select(syspulse::ToolboxPage& page,const QString& id){auto* table=page.findChild<QTableWidget*>("toolboxTools");for(int row=0;row<table->rowCount();++row)if(tux::actions()[table->item(row,0)->data(Qt::UserRole).toInt()].id==id){table->setCurrentCell(row,0);return;}throw std::runtime_error("Native tool is missing in the production toolbox.");}
void wait(QApplication& app,syspulse::ToolboxPage& page){QElapsedTimer clock;clock.start();while(page.isBusy()&&clock.elapsed()<10000){app.processEvents();QThread::msleep(5);}app.processEvents();require(!page.isBusy(),"real native GUI operation completes within its deadline");}
void answer(QMessageBox::StandardButton button,bool& reviewed){QTimer::singleShot(0,[button,&reviewed]{for(auto* widget:QApplication::topLevelWidgets())if(widget->objectName()=="toolboxReview"){auto* box=qobject_cast<QMessageBox*>(widget);if(box){reviewed=box->defaultButton()==box->button(QMessageBox::Cancel)&&box->informativeText().contains("syspulse-diagnostic")&&box->informativeText().contains("--inspect");box->done(button);}}});}
}
int main(int argc,char** argv){QApplication app(argc,argv);app.setApplicationName("SysPulse");app.setApplicationVersion(tux::Version);try{
    syspulse::ToolboxPage page({},false);page.resize(1180,820);page.show();app.processEvents();
    QVector<tux::Result> results;page.onResult=[&](const tux::Result& r){results.append(r);};
    select(page,"keyboard-boot");app.processEvents();
    const auto exact=tux::executionCommand(tux::action("keyboard-boot"));auto* command=page.findChild<QPlainTextEdit*>("toolboxCommand");auto* run=page.findChild<QPushButton*>("toolboxRun");
    require(command&&run&&run->isEnabled()&&command->toPlainText()==tux::preview(exact),"production preview shows the actual packaged helper vector");
    require(results.isEmpty()&&!page.isBusy(),"opening and selecting native tools does not execute them");
    bool reviewed=false;answer(QMessageBox::Cancel,reviewed);run->click();require(reviewed&&results.isEmpty()&&!page.isBusy(),"native review defaults to cancel and cancellation does not execute");
    command->setPlainText("unreviewed shell command"); // Display text cannot supply execution arguments.
    answer(QMessageBox::Ok,reviewed);run->click();wait(app,page);
    require(results.size()==1&&results[0].code==0&&results[0].command==exact,"confirmed native GUI flow runs the fixed kernel reader, independent of preview text");
    require(QJsonDocument::fromJson(results[0].output).object()["data"].toObject().contains("parameters"),"real helper kernel observation reaches the GUI result");
    const auto summary=page.summaryReport();const auto row=summary["results"].toArray()[0].toObject();
    require(summary["mode"]=="summary"&&row["action"]==tux::action("keyboard-boot").title&&
        !row.contains("parameters")&&!row.contains("data")&&!row.contains("command")&&!row.contains("output"),"GUI summary contains the approved task label and excludes native detail fields");
    if(argc==2)require(page.grab().save(QString::fromLocal8Bit(argv[1])),"capture actual native GUI result");
    select(page,"disk-io");answer(QMessageBox::Ok,reviewed);run->click();require(page.isCancellable(),"native sampling exposes cancellation while busy");
    QTimer::singleShot(75,[&]{page.requestStop();});wait(app,page);
    require(results.size()==2&&results.last().cancelled&&results.last().code==130,"production native GUI cancellation reaches the owned helper process");
    tux::HealthDialog health(nullptr,6000);health.show();
    auto* healthTasks=health.findChild<QTableWidget*>("healthTasks");
    auto* healthPreset=health.findChild<QComboBox*>("healthPreset");
    healthPreset->setCurrentIndex(healthPreset->findData("input"));
    const auto reviewedCommand=health.findChild<QPlainTextEdit*>("healthCommands")->toPlainText();
    require(health.results().isEmpty()&&reviewedCommand.contains("syspulse-diagnostic")&&reviewedCommand.contains("keyboard-boot"),"native health preset only previews fixed commands before explicit execution");
    health.findChild<QPushButton*>("healthRun")->click();QElapsedTimer deadline;deadline.start();
    while(!health.findChild<QPushButton*>("healthExport")->isEnabled()&&deadline.elapsed()<10000){app.processEvents();QThread::msleep(5);}
    require(health.results().size()==2&&health.findChild<QLabel*>("healthStatus")->text().startsWith("Finished"),"native preset results complete in the actual health workspace");
    for(int rowIndex=0;rowIndex<healthTasks->rowCount();++rowIndex){
        const auto id=healthTasks->item(rowIndex,0)->data(Qt::UserRole).toString();
        if(!QStringList{"input-kernel","keyboard-boot"}.contains(id))continue;
        require(healthTasks->item(rowIndex,1)->text()!="Not run"&&healthTasks->item(rowIndex,1)->text()!="Running","resolved helper identity updates the selected health row instead of losing its result");
        healthTasks->selectRow(rowIndex);app.processEvents();
        const auto output=health.findChild<QPlainTextEdit*>("healthOutput")->toPlainText();
        require(output.contains("native-c++")&&output.contains(id)&&!output.contains("No result recorded"),"each native health result remains inspectable after the batch completes");
    }
    if(argc==2)require(health.grab().save(QString::fromLocal8Bit(argv[1])+".health.png"),"capture actual native health result");
    std::cout<<checks<<" real native GUI review, execution, privacy, immutable-argument and cancellation checks passed\n";
}catch(const std::exception& e){std::cerr<<e.what()<<'\n';return 1;}}
