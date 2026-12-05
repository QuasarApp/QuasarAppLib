/*
 * Copyright (C) 2018-2027 QuasarApp.
 * Distributed under the lgplv3 software license, see the accompanying
 * Everyone is permitted to copy and distribute verbatim copies
 * of this license document, but changing it is not allowed.
*/

#include "Params/params.h"
#include <QDebug>
#include <QFileInfo>
#include <QCoreApplication>
#include <QCommandLineParser>
#include <QCommandLineOption>
#include <QSet>
#include <deque>
#include <utility>

#ifdef Q_OS_DARWIN
#include <mach-o/dyld.h>
#endif

#ifdef Q_OS_WIN
#include "windows.h"
#else
#include <unistd.h>
#endif

using namespace QuasarAppUtils;
QMap<QString, QString> Params::params = QMap<QString, QString>();
QString Params::appPath = "";
QString Params::appName = "";
Help::Section Params::userHelp = {};
QList<QCommandLineOption> Params::inputOptions = {};


bool Params::isEndable(const QString& key) {
    return params.contains(key);
}

void Params::log(const QString &log, VerboseLvl vLvl) {

    auto lvl = getVerboseLvl();
    if (vLvl <= lvl) {

        switch (vLvl) {

        case VerboseLvl::Error:
            qCritical().noquote() << log;
            break;

        case VerboseLvl::Warning: {
            qWarning().noquote() << log;
            break;
        }
        case VerboseLvl::Debug: {
            qDebug().noquote() << log;
            break;
        }

        case VerboseLvl::Info:
        default: {
            qInfo().noquote() <<  log;
            break;
        }

        }

    }
}


VerboseLvl Params::getVerboseLvl() {
    return static_cast<VerboseLvl>(getArg("verbose", DEFAULT_VERBOSE_LVL).toInt());
}

bool Params::isDebug() {
    return getVerboseLvl() >= VerboseLvl::Debug;
}

bool Params::isDebugBuild() {
#ifdef QT_DEBUG
    return true;
#else
    return false;
#endif
}

void Params::showHelp() {

    if (inputOptions.size() > 1) {
        showHelpForInputOptions();
    } else {
        Help::print(userHelp);
    }
}

void Params::showHelpForInputOptions() {
    Help::print(getHelpOfInputOptions());
}

Help::Section Params::getHelpOfInputOptions() {

    if (inputOptions.size() <= 1 ) {
        return {};
    }

    return Help::Section{{"Information about using options", optionsToHelp(inputOptions)}};
}

const Help::Section &Params::getHelp() {
    return userHelp;
}

const QMap<QString, QString>& Params::getUserParamsMap() {
    return params;
}

void Params::clearParsedData() {
    params.clear();
    appPath = "";
    appName = "";
}

QString Params::getCurrentExecutable() {
    return getCurrentExecutableDir() + "/" + appName;
}

QString Params::getCurrentExecutableDir() {
    return appPath;
}

QList<QCommandLineOption> Params::availableArguments() {
    return QList<QCommandLineOption>{
        QCommandLineOption(QStringLiteral("verbose"),
                           QStringLiteral("level"),
                           QStringLiteral("Shows debug log")),
        QCommandLineOption(QStringLiteral("fileLog"),
                           QStringLiteral("path"),
                           QStringLiteral("Sets path of log file. Default it is path to executable file with suffix '.log'"))
    };
}

int Params::size() {
    return params.size();
}

namespace {

/**
 * @brief strippedOptionName This method return the option name without the
 * leading dash ("-verbose" -> "verbose").
 * @param name This is raw option name.
 * @return option name without the leading dash.
 */
QString strippedOptionName(const QString &name) {
    return name.startsWith(QLatin1Char('-')) ? name.mid(1) : name;
}

} // namespace

Help::Options Params::optionsToHelp(const QList<QCommandLineOption> &options) {
    Help::Options help;
    for (const QCommandLineOption &option : options) {
        const QStringList names = option.names();
        if (names.isEmpty())
            continue;

        QString left = QLatin1Char('-') + names.join(QStringLiteral(" / -"));
        if (!option.valueName().isEmpty())
            left += " <" + option.valueName() + '>';

        help.insert(left, option.description());
    }

    return help;
}

bool Params::parseWithQCommandLineParser(const QStringList &paramsArray,
                                         const QList<QCommandLineOption> &availableOptions) {

    QCommandLineParser parser;

    // The QCommandLineParser keeps the added options as pointers, so the
    // QCommandLineOption objects are stored in a local deque that stays
    // alive while the parser is in use. The deque is used instead of a
    // QVector/QList because appending to them can reallocate the storage
    // and invalidate the pointers that are stored in the optionByName map.
    std::deque<QCommandLineOption> optionList;
    QMap<QString, const QCommandLineOption *> optionByName; // the option name (without the dash) -> the option
    for (const QCommandLineOption &option : availableOptions) {
        const QStringList names = option.names();
        if (names.isEmpty())
            continue;

        // The option is registered in the parser only once (an option can
        // have several names), but all of its names are mapped to the
        // registered option, so every name of the option is accepted on
        // the command line.
        bool registered = false;
        for (const QString &rawName : names) {
            const QString name = strippedOptionName(rawName);
            if (name.isEmpty() || optionByName.contains(name))
                continue; // the first definition of the name wins

            if (!registered) {
                QCommandLineOption optionCopy = option;
                if (!parser.addOption(optionCopy))
                    break; // the option can not be registered (a duplicate name)

                optionList.push_back(std::move(optionCopy));
                registered = true;
            }

            optionByName.insert(name, &optionList.back());
        }
    }

    // The QuasarApp options use the single dash prefix ("-verbose"), the
    // QCommandLineParser expects the double dash form ("--verbose") for the
    // long options. Only the tokens that are the names of the registered
    // options are transformed, the other tokens (the values, the positional
    // arguments and the unknown options) are passed to the parser as they
    // are. The arguments after the "--" separator are positional and are
    // not transformed as well.
    QStringList parserArgs;
    parserArgs.reserve(paramsArray.size());
    bool positionalMode = false;
    for (const QString &token : paramsArray) {
        if (positionalMode) {
            parserArgs.append(token);
            continue;
        }

        if (token == QLatin1String("--")) {
            positionalMode = true;
            parserArgs.append(token);
            continue;
        }

        if (token.startsWith(QLatin1Char('-')) && token.size() > 1
                && !token.startsWith(QLatin1String("--"))
                && optionByName.contains(token.mid(1).section(QLatin1Char('='), 0, 0))) {
            parserArgs.append(QLatin1Char('-') + token);
            continue;
        }

        parserArgs.append(token);
    }

    // The QCommandLineParser::parse method removes the first argument of
    // the list (the executable name) before the parsing. The paramsArray
    // does not contain the executable name, so a placeholder is prepended.
    parserArgs.prepend(QStringLiteral("quasarapp"));

    if (!parser.parse(parserArgs)) {
        qCritical() << parser.errorText();
        return false;
    }

    // The parsed options are stored in the params map, for the repeated
    // options the last value wins.
    for (auto it = optionByName.constBegin(); it != optionByName.constEnd(); ++it) {
        const QString &name = it.key();
        if (!parser.isSet(name))
            continue;

        params[name] = parser.value(name);
    }

    // The options that were used on the command line are stored for the
    // help message generation. An option with several names is stored only
    // once.
    QSet<const QCommandLineOption *> usedOptions;
    for (auto it = optionByName.constBegin(); it != optionByName.constEnd(); ++it) {
        if (parser.isSet(it.key()))
            usedOptions.insert(it.value());
    }

    for (const QCommandLineOption *option : std::as_const(usedOptions)) {
        inputOptions.append(*option);
    }

    // The positional arguments are stored with the empty value.
    for (const QString &positionalArgument : parser.positionalArguments())
        params[positionalArgument] = QString();

    return true;
}

bool Params::parseParams(const int argc, const char *argv[], const QList<QCommandLineOption>& options) {

    QStringList params;
    for (int i = 1; i < argc; i++) {
        params.push_back(argv[i]);
    }

    return parseParams(params, options);
}

bool Params::parseParams(int argc, char *argv[], const QList<QCommandLineOption>& options) {
    return parseParams(argc, const_cast<const char**>(argv), options);
}

bool Params::parseParams(const QStringList &paramsArray, const QList<QCommandLineOption> &options) {
    params.clear();

    // The available options are the union of the user options and the
    // QuasarAppLib base options. The help message is generated from this
    // merged list (the QCommandLineOption class has no group concept, so
    // all the options are stored in one help section).
    QList<QCommandLineOption> availableOptions = options;
    availableOptions.append(availableArguments());

    userHelp.clear();
    userHelp.insert(QStringLiteral("Available options"), optionsToHelp(availableOptions));

#ifdef Q_OS_WIN
    char buffer[MAX_PATH];
    memset(buffer, 0, sizeof buffer);

    GetModuleFileNameA(nullptr, buffer, MAX_PATH);
    appPath = QFileInfo(buffer).absolutePath();
    appName = QFileInfo(buffer).fileName();
#endif

#ifdef Q_OS_LINUX
    char path[2048];
    memset(path, 0, sizeof path);

    if (readlink("/proc/self/exe", path, 2048) < 0) {
        qCritical() << "parseParams can't get self path!";
        return false;
    }
    appPath =  QFileInfo(path).absolutePath();
    appName =  QFileInfo(path).fileName();

#endif
#ifdef Q_OS_DARWIN
    uint32_t size = 0;
    _NSGetExecutablePath(nullptr, &size);  // request to buffer size
    std::vector<char> buffer(size);
    if (_NSGetExecutablePath(buffer.data(), &size) == 0) {
        appPath =  QString::fromUtf8(buffer.data());
    } else {
        appPath =  QString();
    }

    appName =  QCoreApplication::applicationName();
#endif

    if (!appPath.size()) {
        return false;
    }

    if (!parseWithQCommandLineParser(paramsArray, availableOptions)) {
        return false;
    }

    printWorkingOptions();

    return true;
}

void Params::printWorkingOptions() {
    qDebug() << "--- Working options table start ---";

    QMap<QString, QString>::const_iterator iter = params.constBegin();
    while (iter != params.constEnd()) {

        QString row = QString{"Option[%0]"}.arg(iter.key());

        QString value = iter.value();
        if (!value.isEmpty()) {
            row += QString{": %1"}.arg(value);
        }

        qDebug() << row;

        ++iter;
    }

    qDebug() << "--- Working options table end ---";
}

QString Params::getArg(const QString& key,const QString& def) {
    return params.value(key, def);
}

void Params::setArg(const QString &key, const QString &val) {
    params.insert(key, val);
}

void Params::setEnable(const QString &key, bool enable) {
    if (enable) {
        params.insert(key, "");
    } else {
        params.remove(key);
    }
}
