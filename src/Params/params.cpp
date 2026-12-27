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
#include <iostream>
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
QList<QCommandLineOption> Params::inputOptions = {};
QStringList Params::parsedPositionalArguments = {};
QString Params::userHelpText = QString();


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

namespace {

/**
 * @brief canGenerateHelpText This method checks if the Qt
 *  QCommandLineParser::helpText method can be called safely: the helpText
 *  method reads the executable name from the QCoreApplication::arguments
 *  method for the usage line of the help text and it would crash inside
 *  the Qt library if the application instance has an empty arguments list.
 *  An application without a QCoreApplication instance is safe (the
 *  helpText method uses the "<executable_name>" placeholder for the usage
 *  line).
 * @return true if the QCommandLineParser::helpText method can be called.
 */
bool canGenerateHelpText() {
    return !QCoreApplication::instance() || !QCoreApplication::arguments().isEmpty();
}

} // namespace

void Params::showHelp() {

    if (inputOptions.size() > 1) {
        showHelpForInputOptions();
    } else {
        std::cout << getHelp().toStdString() << std::endl;
    }
}

void Params::showHelpForInputOptions() {
    std::cout << getHelpOfInputOptions().toStdString() << std::endl;
}

QString Params::getHelpOfInputOptions() {

    if (inputOptions.isEmpty()) {
        return {};
    }

    // The help message about the used options is generated with the Qt
    // QCommandLineParser::helpText method: the used options are registered
    // in a QCommandLineParser and the complete help information of the
    // parser (the usage line and the "Options:" section) is returned.
    // The QCommandLineParser keeps the added options as pointers, so the
    // option copies are stored in a local deque that stays alive while the
    // parser is in use.
    std::deque<QCommandLineOption> optionStorage;
    QCommandLineParser parser;
    for (const QCommandLineOption &option : std::as_const(inputOptions)) {
        optionStorage.push_back(option);
        parser.addOption(optionStorage.back());
    }

    if (!canGenerateHelpText())
        return {};

    return parser.helpText();
}

QString Params::getHelp() {
    return userHelpText;
}

const QMap<QString, QString>& Params::getUserParamsMap() {
    return params;
}

QStringList Params::positionalArguments() {
    return parsedPositionalArguments;
}

void Params::clearParsedData() {
    params.clear();
    inputOptions.clear();
    parsedPositionalArguments.clear();
    userHelpText.clear();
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

bool Params::parseWithQCommandLineParser(const QStringList &paramsArray,
                                         const QList<QCommandLineOption> &availableOptions,
                                         const QList<PositionalArgument> &positionalArguments) {

    QCommandLineParser parser;

    // The single dash word option mode of the Qt QCommandLineParser is the
    // ParseAsLongOptions mode (the mode the Qt tools - uic, rcc - have
    // always parsed their arguments with): a single dash token that is not
    // the name of a registered option is the unknown option with the name
    // the user typed it ("-hos" -> "Unknown option 'hos'."), it is not
    // split into its characters by the default ParseAsCompactedShortOptions
    // mode ("-abc" -> "Unknown options: b, c."). The unknown option error
    // of the run is the native QCommandLineParser error text of the Qt
    // library (the issue #95 mechanism of mr.spawner: the compacted short
    // option mode named the mistyped single dash option with the character
    // list of it).
    parser.setSingleDashWordOptionMode(QCommandLineParser::ParseAsLongOptions);

    // The registered positional arguments are passed to the parser as they
    // are (the Qt QCommandLineParser::addPositionalArgument equivalent):
    // they are collected by the parser in the command line order and are
    // shown in the help message of the parser.
    for (const PositionalArgument &positionalArgument : positionalArguments)
        parser.addPositionalArgument(positionalArgument.name,
                                     positionalArgument.description,
                                     positionalArgument.valueName);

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

    // The help message of the current parsing context is generated with
    // the Qt QCommandLineParser::helpText method: the complete help
    // information (the usage line, the "Options:" section with the
    // registered options and the "Arguments:" section with the registered
    // positional arguments), as in the Qt way of the command line parsing.
    // It is captured before the parse call, so the help message is
    // available even if the parse fails, and it is context dependent: it
    // is regenerated on every parseParams call for the current context.
    if (canGenerateHelpText())
        userHelpText = parser.helpText();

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

    // The positional arguments are stored in the command line order (the
    // Qt QCommandLineParser::positionalArguments equivalent) and with the
    // empty value in the params map.
    parsedPositionalArguments = parser.positionalArguments();
    for (const QString &positionalArgument : std::as_const(parsedPositionalArguments))
        params[positionalArgument] = QString();

    return true;
}

bool Params::parseParams(const int argc, const char *argv[], const QList<QCommandLineOption>& options,
                         const QList<PositionalArgument>& positionalArguments) {

    QStringList params;
    for (int i = 1; i < argc; i++) {
        params.push_back(argv[i]);
    }

    return parseParams(params, options, positionalArguments);
}

bool Params::parseParams(int argc, char *argv[], const QList<QCommandLineOption>& options,
                         const QList<PositionalArgument>& positionalArguments) {
    return parseParams(argc, const_cast<const char**>(argv), options, positionalArguments);
}

bool Params::parseParams(const QStringList &paramsArray, const QList<QCommandLineOption> &options,
                         const QList<PositionalArgument> &positionalArguments) {
    // The parsed data of the previous parseParams call is dropped: the
    // context dependent help workflow of the Qt QCommandLineParser example
    // parses the command line more than once (the first parse collects the
    // command, the second parse adds the command specific options) and the
    // parsed state of the old context must not leak into the new one.
    params.clear();
    inputOptions.clear();
    parsedPositionalArguments.clear();
    userHelpText.clear();

    // The available options are the union of the user options and the
    // QuasarAppLib base options. The help message is generated with the
    // QCommandLineParser::helpText method from this merged list (the
    // QCommandLineOption class has no group concept, so all the options
    // are in the "Options:" section of the help text).
    QList<QCommandLineOption> availableOptions = options;
    availableOptions.append(availableArguments());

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

    if (!parseWithQCommandLineParser(paramsArray, availableOptions, positionalArguments)) {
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
