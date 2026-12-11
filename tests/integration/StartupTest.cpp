#include "platform/common/StartupController.h"
#include <QTemporaryDir>
#include <QFile>
#include <QDir>
#include <QtTest>
using namespace daymark;
class StartupTest:public QObject {
    Q_OBJECT
private slots:
    void explicitRegistrationAndDisablePreserveOtherEntries() {
        QTemporaryDir dir;const auto path=dir.filePath(QStringLiteral("startup.ini"));
        QSettings settings(path,QSettings::IniFormat);settings.setValue(QStringLiteral("OtherApp"),QStringLiteral("other"));settings.sync();
        StartupController startup(path);QVERIFY(startup.supported());QVERIFY(!startup.enabled());
        QVERIFY(startup.setEnabled(true));QVERIFY(startup.enabled());
        settings.sync();const auto command=settings.value(QStringLiteral("Daymark")).toString();
        QVERIFY(command.startsWith(QLatin1Char('"')) && command.endsWith(QStringLiteral("\" --autostart")));
        QVERIFY(startup.setEnabled(false));QVERIFY(!startup.enabled());
        settings.sync();QCOMPARE(settings.value(QStringLiteral("OtherApp")).toString(),QStringLiteral("other"));
    }
    void managedEntryRejectsOutsideAndNestedPaths(){
        QTemporaryDir dir;QVERIFY(QDir().mkpath(dir.filePath("update-state/tools/4.2.0")));
        const auto entry=dir.filePath("update-state/tools/4.2.0/daymark-updater.exe");QFile image(entry);QVERIFY(image.open(QIODevice::WriteOnly));image.close();
        QVERIFY(StartupController::validManagedEntry(dir.path(),entry));
        QVERIFY(!StartupController::validManagedEntry(dir.filePath("update-state"),entry));
        QVERIFY(!StartupController::validManagedEntry(dir.path(),QCoreApplication::applicationFilePath()));
        StartupController settings(dir.filePath("run.ini"));QVERIFY(settings.refreshRegistration());QVERIFY(!settings.enabled());
    }
    void silentPolicyAndPersistence(){
        QTemporaryDir dir;const auto path=dir.filePath("startup.ini");StartupController first(path);
        QVERIFY(!first.hideMainWindow());QVERIFY(first.setHideMainWindow(true));StartupController restored(path);
        QVERIFY(restored.hideMainWindow());QVERIFY(restored.shouldHideMain(true,false,true));
        QVERIFY(!restored.shouldHideMain(false,false,true));QVERIFY(!restored.shouldHideMain(true,true,true));QVERIFY(!restored.shouldHideMain(true,false,false));
    }
    void refreshesOnlyAlreadyEnabledSameInstallation(){
        QTemporaryDir dir;const auto path=dir.filePath("startup.ini");QSettings settings(path,QSettings::IniFormat);
        const auto previous=QLatin1Char('"')+QDir::toNativeSeparators(QCoreApplication::applicationFilePath())+QLatin1Char('"');
        settings.setValue("Daymark",previous);settings.sync();StartupController startup(path);
        QVERIFY(startup.refreshRegistration());settings.sync();QCOMPARE(settings.value("Daymark").toString(),previous+QStringLiteral(" --autostart"));
        settings.setValue("Daymark",QStringLiteral("\"different-install/daymark.exe\""));settings.sync();StartupController other(path);
        QVERIFY(other.refreshRegistration());settings.sync();QCOMPARE(settings.value("Daymark").toString(),QStringLiteral("\"different-install/daymark.exe\""));
    }
    void failedWriteHasActionableError() {
        QTemporaryDir dir;QFile blocker(dir.filePath(QStringLiteral("file")));QVERIFY(blocker.open(QIODevice::WriteOnly));blocker.close();
        StartupController startup(blocker.fileName()+QStringLiteral("/startup.ini"));
        QVERIFY(!startup.setEnabled(true));QVERIFY(!startup.errorText().isEmpty());
    }
};
QTEST_GUILESS_MAIN(StartupTest)
#include "StartupTest.moc"
