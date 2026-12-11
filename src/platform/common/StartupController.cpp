#include "StartupController.h"
#include <QCoreApplication>
#include <QDir>
#include <QFileInfo>
#include <QProcess>
#include <QJsonDocument>
#include <QJsonObject>
#ifdef Q_OS_WIN
#include <windows.h>
#endif

namespace daymark {
StartupController::StartupController(const QString& isolatedSettings,QObject* parent):QObject(parent)
{
    if(!isolatedSettings.isEmpty())m_settings=std::make_unique<QSettings>(isolatedSettings,QSettings::IniFormat);
#ifdef Q_OS_WIN
    else m_settings=std::make_unique<QSettings>(QStringLiteral("HKEY_CURRENT_USER\\Software\\Microsoft\\Windows\\CurrentVersion\\Run"),QSettings::NativeFormat);
#endif
    m_preferences=isolatedSettings.isEmpty()?std::make_unique<QSettings>():std::make_unique<QSettings>(isolatedSettings+QStringLiteral(".preferences"),QSettings::IniFormat);
    m_hideMain=m_preferences->value(QStringLiteral("startupHideMainWindow"),false).toBool();
    m_enabled=m_settings && !m_settings->value(QStringLiteral("Daymark")).toString().isEmpty();
}
bool StartupController::setHideMainWindow(bool value)
{
    m_error.clear();if(m_enabled && !setEnabled(true))return false;
    m_preferences->setValue(QStringLiteral("startupHideMainWindow"),value);m_preferences->sync();
    if(m_preferences->status()!=QSettings::NoError){m_error=tr("无法保存启动显示设置，请检查目录权限后重试。");emit changed();return false;}
    m_hideMain=value;emit changed();return true;
}
bool StartupController::supported()const{return bool(m_settings);}
bool StartupController::enabled()const{return m_enabled;}
bool StartupController::validManagedEntry(const QString& root,const QString& entry)
{
    const auto base=QFileInfo(root).canonicalFilePath(),file=QFileInfo(entry).canonicalFilePath();
    if(base.isEmpty() || file.isEmpty() || QFileInfo(file).fileName().compare(QStringLiteral("daymark-updater.exe"),Qt::CaseInsensitive)!=0)return false;
    const auto relative=QDir(base).relativeFilePath(file);
    const auto parts=relative.split('/');
    return parts.size()==1 || (parts.size()==4 && parts[0]==QStringLiteral("update-state") && parts[1]==QStringLiteral("tools") && parts[2]!=QStringLiteral(".."));
}
QString StartupController::launchCommand()
{
    auto executable=QCoreApplication::applicationFilePath();
    auto folder=QFileInfo(executable).dir();auto versions=folder;versions.cdUp();
    if(versions.dirName()==QStringLiteral("versions")){
        versions.cdUp();
        if(QFileInfo::exists(versions.filePath(QStringLiteral("bootstrap-release.json")))){
            QProcess process;
#ifdef Q_OS_WIN
            process.setCreateProcessArgumentsModifier([](QProcess::CreateProcessArguments* args){args->flags|=CREATE_NO_WINDOW;});
#endif
            process.start(versions.filePath(QStringLiteral("daymark-update-cli.exe")),{QStringLiteral("capabilities"),QStringLiteral("--root"),versions.absolutePath()});
            if(!process.waitForFinished(5000) || process.exitStatus()!=QProcess::NormalExit || process.exitCode()!=0){process.kill();process.waitForFinished(1000);m_error=tr("无法验证开机启动入口，请稍后重试。");return {};}
            const auto entry=QJsonDocument::fromJson(process.readAllStandardOutput()).object().value(QStringLiteral("autostart_entry")).toString();
            if(!validManagedEntry(versions.absolutePath(),entry)){m_error=tr("启动工具版本不匹配，请修复安装后重试。");return {};}
            executable=entry;
        }
    }
    return QLatin1Char('"')+QDir::toNativeSeparators(executable)+QLatin1Char('"')+QStringLiteral(" --autostart");
}
bool StartupController::refreshRegistration()
{
    if(!m_enabled)return true;
    const auto previous=m_settings->value(QStringLiteral("Daymark")).toString();
    auto directory=QFileInfo(QCoreApplication::applicationFilePath()).dir();auto parent=directory;parent.cdUp();
    if(parent.dirName()==QStringLiteral("versions"))parent.cdUp();else parent=directory;
    const auto prefix=QLatin1Char('"')+QDir::toNativeSeparators(parent.absolutePath())+QDir::separator();
    if(!previous.startsWith(prefix,Qt::CaseInsensitive))return true;
    return setEnabled(true);
}
bool StartupController::setEnabled(bool value)
{
    m_error.clear();
    if(!m_settings){m_error=tr("此平台尚未提供开机启动适配，请通过系统登录项设置。");emit changed();return false;}
    // Explicit opt-in or refresh of the same installation's existing registration.
    if(value){
        const auto command=launchCommand();if(command.isEmpty()){emit changed();return false;}
        m_settings->setValue(QStringLiteral("Daymark"),command);
    }
    else m_settings->remove(QStringLiteral("Daymark"));
    m_settings->sync();
    if(m_settings->status()!=QSettings::NoError){m_error=tr("无法更新开机启动。请检查当前用户权限或系统启动项策略后重试。");emit changed();return false;}
    m_enabled=value;emit changed();return true;
}
}
