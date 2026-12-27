/*
 * Copyright (C) 2018-2027 QuasarApp.
 * Distributed under the lgplv3 software license, see the accompanying
 * Everyone is permitted to copy and distribute verbatim copies
 * of this license document, but changing it is not allowed.
*/

#ifndef PARAMS_H
#define PARAMS_H

#include <QMap>
#include <QVariant>
#include <QCommandLineOption>
#include <QList>
#include <QString>
#include "Core/quasarapp_global.h"

namespace QuasarAppUtils {


/**
 * @brief The PositionalArgument struct describes a positional argument of
 *  the application for the Params::parseParams methods and for the help
 *  message generation. It is the QuasarAppLib equivalent of the standard
 *  Qt QCommandLineParser::addPositionalArgument(name, description, syntax)
 *  method (the Qt QCommandLineParser::PositionalArgument type is not a
 *  public type in Qt 6, so the positional arguments are described with
 *  this struct).
 */
struct QUASARAPPSHARED_EXPORT PositionalArgument {
    /// @brief name This is the name of the positional argument.
    QString name;
    /// @brief description This is the description of the positional argument (shown in the "Arguments:" section of the help message).
    QString description;
    /// @brief valueName This is the value name (the syntax) of the positional argument (the third argument of the Qt QCommandLineParser::addPositionalArgument method).
    QString valueName;
};


/**
 * @brief The VerboseLvl enum uses for sets log level.
 */
enum VerboseLvl {
    /// Error message. This logs will marked as a **Error** and printing if the verbose lvl >= 0
    Error   = 0x0,
    /// Warning message. This logs will marked as a **Warning** and printing if the verbose lvl >= 1
    Warning = 0x1,
    /// General information. This logs will marked as a **Info** and and printing if the verbose lvl >= 2.
    Info    = 0x2,
    /// Debug message. This logs will marked as a **Debug** and printing if the verbose lvl >= 3
    Debug   = 0x3,

};
#ifdef QA_DISABLE_LOG
#define DEFAULT_VERBOSE_LVL "0"
#else
#ifdef QT_DEBUG
#define DEFAULT_VERBOSE_LVL "3"
#else
#define DEFAULT_VERBOSE_LVL "2"
#endif
#endif

/**
 * @brief The Params class Contains functions for working with input arguments and logs.
 * This Class support next commandline arguments.
 *  * **-verbose** (level 1 - 3) Shows debug log
 *  * **-fileLog** (path to file) Sets path of log file. Default it is path to executable file with suffix '.log'
 *
 * @note The command line arguments are parsed with the QCommandLineParser class.
 *  The standard double dash option form ("--verbose 3") is supported as well,
 *  and the "--" argument ends the options parsing (everything after it is
 *  treated as a positional argument). The parser runs in the
 *  QCommandLineParser::ParseAsLongOptions single dash word option mode (the
 *  mode the Qt tools - uic, rcc - parse their arguments with): an unknown
 *  single dash token is reported as the unknown option with the name the
 *  user typed it ("-hos" -> "Unknown option 'hos'."), the compacted short
 *  option form of the default Qt parsing mode is not accepted (the issue
 *  #95 of mr.spawner).
 *
 * @note The QuasarAppUtils::OptionData class and the OptionsDataList type
 *  were removed from the library (issue #85). The available options are
 *  described with the standard Qt QCommandLineOption class now, so the
 *  parseParams methods take a QList<QCommandLineOption> argument and the
 *  deprecated/removed option states of the removed OptionData class are no
 *  longer supported.
 *
 * @note The full Qt way of the command line parsing is supported as well
 *  (the QCommandLineParser workflow, see the helpText example of the
 *  Qt documentation): the parseParams methods take an optional list of
 *  the positional argument descriptions (the
 *  QuasarAppUtils::PositionalArgument struct, the Qt
 *  QCommandLineParser::addPositionalArgument equivalent), the parsed positional
 *  arguments are available in the command line order with the
 *  Params::positionalArguments method and the help message (generated with
 *  the Qt QCommandLineParser::helpText method, returned by the
 *  Params::getHelp method) contains the "Arguments:" section with the
 *  registered positional arguments, like the Qt help text. The context
 *  dependent help workflow of the Qt
 *  example is supported by calling parseParams again with the command
 *  specific options and positional arguments: the help is regenerated
 *  for the new context on every parseParams call.
 *
 *  **Example (the context dependent help of the Qt helpText example):**
 *
 * ```cpp
 * // the first context: only the "command" positional argument is known.
 * const QList<PositionalArgument> commandArg{
 *     {"command", "The command to execute.", QString()}};
 * Params::parseParams(QStringList{"resize"}, {}, commandArg);
 *
 * const QStringList args = Params::positionalArguments();
 * const QString command = args.isEmpty() ? QString() : args.first();
 * if (command == "resize") {
 *     // the second context: the resize specific option and argument.
 *     const QList<QCommandLineOption> resizeOptions{
 *         QCommandLineOption("size", "New size.", "new_size")};
 *     const QList<PositionalArgument> resizeArg{
 *         {"resize", "Resize the object to a new size.", "resize [resize_options]"}};
 *     Params::parseParams(QStringList{"resize", "-size", "100"}, resizeOptions, resizeArg);
 *     // the Params::getHelp now returns the context dependent help.
 * }
 * ```
 *
 * ### Usage
 *
 * ```cpp
 *
 * #include <quasarapp.h>
 *
 * if (!QuasarAppUtils::Params::parseParams(argc, argv)) {
 *     QuasarAppUtils::Params::log("Warning message", QuasarAppUtils::Warning);
 *     QuasarAppUtils::Params::showHelp();
 *     exit(0);
 * }
 *
 * ```
 */
class QUASARAPPSHARED_EXPORT Params
{
public:
    Params() = delete;

    /**
     * @brief parseParams Parse input data of started application.
     * @param argc Count of arguments.
     * @param argv Array of arguments.
     * @param options This is list of the available options for parse. The
     *  options are described with the standard Qt QCommandLineOption class
     *  (the option names must not start with a dash, the QuasarApp single
     *  dash form "-verbose" is accepted as well). If you skip this argument
     *  then QuasarAppLib will not check input options.
     * @param positionalArguments This is list of the available positional
     *  arguments for parse. The positional arguments are described with the
     *  QuasarAppUtils::PositionalArgument struct (the Qt
     *  QCommandLineParser::addPositionalArgument equivalent) and are shown
     *  in the "Arguments:" section of the help message generated with the QCommandLineParser::helpText method. The parsed
     *  positional arguments are available in the command line order with
     *  the Params::positionalArguments method.
     * @return true if all arguments read successful else false.
     * @note see the note of the Params class about the removal of the
     *  QuasarAppUtils::OptionData class.
     */
    static bool parseParams(const int argc, const char *argv[], const QList<QCommandLineOption>& options = {},
                            const QList<PositionalArgument>& positionalArguments = {});

    /**
     * @brief parseParams Parse input data of started application.
     * @param argc Count of arguments.
     * @param argv Array of arguments.
     * @param options This is list of the available options for parse. The
     *  options are described with the standard Qt QCommandLineOption class
     *  (the option names must not start with a dash, the QuasarApp single
     *  dash form "-verbose" is accepted as well). If you skip this argument
     *  then QuasarAppLib will not check input options.
     * @param positionalArguments This is list of the available positional
     *  arguments for parse. The positional arguments are described with the
     *  QuasarAppUtils::PositionalArgument struct (the Qt
     *  QCommandLineParser::addPositionalArgument equivalent) and are shown
     *  in the "Arguments:" section of the help message generated with the QCommandLineParser::helpText method. The parsed
     *  positional arguments are available in the command line order with
     *  the Params::positionalArguments method.
     * @return true if all arguments read successful else false.
     * @note see the note of the Params class about the removal of the
     *  QuasarAppUtils::OptionData class.
     */
    static bool parseParams(int argc, char *argv[], const QList<QCommandLineOption>& options = {},
                            const QList<PositionalArgument>& positionalArguments = {});

    /**
     * @brief parseParams Parse input data of started application.
     * @param paramsArray Arguments.
     * @param options This is list of the available options for parse. The
     *  options are described with the standard Qt QCommandLineOption class
     *  (the option names must not start with a dash, the QuasarApp single
     *  dash form "-verbose" is accepted as well). If you skip this argument
     *  then QuasarAppLib will not check input options.
     * @param positionalArguments This is list of the available positional
     *  arguments for parse. The positional arguments are described with the
     *  QuasarAppUtils::PositionalArgument struct (the Qt
     *  QCommandLineParser::addPositionalArgument equivalent) and are shown
     *  in the "Arguments:" section of the help message generated with the QCommandLineParser::helpText method. The parsed
     *  positional arguments are available in the command line order with
     *  the Params::positionalArguments method.
     * @return true if all arguments read successful else false.
     * @note see the note of the Params class about the removal of the
     *  QuasarAppUtils::OptionData class.
     */
    static bool parseParams(const QStringList& paramsArray, const QList<QCommandLineOption>& options = {},
                            const QList<PositionalArgument>& positionalArguments = {});

    /**
     * @brief positionalArguments This method returns the positional
     *  arguments of the last parseParams call in the command line order
     *  (the Qt QCommandLineParser::positionalArguments equivalent). The
     *  positional arguments are also stored in the params map with the
     *  empty value, so they can be checked with the Params::isEndable
     *  method as well.
     * @return the parsed positional arguments in the command line order.
     */
    static QStringList positionalArguments();

    /**
     * @brief getArg return string value of a @a key if key is exits else return a @a def value.
     *  If a @a def value not defined returns empty string.
     * @param key This is key of a console argument.
     * @param def This is Default value. If key not exits This function will return a default value.
     * @return a string value of argument.
     */
    static QString getArg(const QString& key, const QString &def = {});

    /**
     * @brief setArg sets a new value of a @a key.
     * @param key This is a name of sets option.
     * @param val This is a new value of the @a key.
     */
    static void setArg(const QString& key, const QString& val);

    /**
     * @brief setEnable This method sets boolean value of key.
     * @param key This is name of the console option.
     * @param enable New value of key.
     * @note For check is enable @a key argument use the Params::isEndable method.
     */
    static void setEnable(const QString& key, bool enable);

    /**
     * @brief isEndable This method check if enable a @a key argument.
     * @param key This is name of the validate arguments
     * @return true if argument enabled.
     */
    static bool isEndable(const QString& key);

    /**
     * @brief log This method print @a log text on console.
     * @param log This is printed text message.
     * @param vLvl This is verbose level of message, for get more information see the QuasarAppUtils::VerboseLvl enum.
     * @note All messages will be printed according to the current verbose setting.
     * @note The verbose level sets by verbose option on console.
     */
    [[deprecated("Use QALogger and qt debug functions(qDebug, qInfo, qError...)")]]
    static void log(const QString& log, VerboseLvl vLvl = VerboseLvl::Debug);

    /**
     * @brief getVerboseLvl This method return the verbose log level.
     * @return verbose log lvl.
     */
    static VerboseLvl getVerboseLvl();

    /**
     * @brief isDebug This method return true if the application verbose level >= VerboseLvl::Debug.
     * @return true if a verbose level >= VerboseLvl::Debug
     */
    static bool isDebug();

    /**
     * @brief isDebugBuild This method return true if the library buildet in debug mode.
     * @return true if this library buildet in debug mode.
     */
    [[deprecated("Use Qt MACROSSSES")]]
    static bool isDebugBuild();

    /**
     * @brief size This method return count of the all input arguments.
     * @return size of all params array.
     */
    static int size();

    /**
     * @brief showHelp This method shows all help message.
     */
    static void showHelp();

    /**
     * @brief showHelpForInputOptions This method show help for each input option.
     * @note Before using of this method invoke the parseParams method. This is needed for generate the help message.
     *
     * **Example:**
     *
     * ```bash
     * myTool help option1 -option2 arguments
     * ```
     */
    static void showHelpForInputOptions();

    /**
     * @brief getHelpOfInputOptions This method returns the help message
     *  about the options that were used on the command line. The help is
     *  generated with the Qt QCommandLineParser::helpText method: the
     *  complete help information of the used options (the usage line and
     *  the "Options:" section).
     * @note Before using of this method invoke the parseParams method. This is needed for generate the help message.
     * @return the help message about the used input options; an empty
     *  string if no options were used on the command line.
     */
    static QString getHelpOfInputOptions();

    /**
     * @brief getHelp This method returns the complete help message of the
     *  current parsing context, generated with the Qt
     *  QCommandLineParser::helpText method: the usage line, the "Options:"
     *  section with all the available options and the "Arguments:" section
     *  with the registered positional arguments (the help text of the Qt
     *  way of the command line parsing).
     * @note Before using of this method invoke the parseParams method. This is needed for generate the help message.
     * @return the complete help message of the last parseParams call; an
     *  empty string if the parseParams method was not called.
     */
    static QString getHelp();

    /**
     * @brief getUserParamsMap This method return const reference to the parsed arguments map.
     * @return A map object with parsed arguments.
     */
    static const QMap<QString, QString> &getUserParamsMap();

    /**
     * @brief clearParsedData This method clear all parsed data.
     */
    static void clearParsedData();

    /**
     * @brief getCurrentExecutable This method return path to the current executable.
     * @return path to current executable.
     */
    static QString getCurrentExecutable();

    /**
     * @brief getCurrentExecutableDir This method return a path to a folder with the current executable.
     * @return path of the folder with current executable.
     */
    static QString getCurrentExecutableDir();

    /**
     * @brief availableArguments This method return list of the available arguments of QuasarAppLibrary
     * @return list of the available arguments
     */
    static QList<QCommandLineOption> availableArguments();

private:

    /**
     * @brief parseWithQCommandLineParser This is a private method for parsing the input options.
     * The available QCommandLineOption objects are registered in the
     * QCommandLineParser and the input parameters are parsed with the
     * QCommandLineParser class using the standard Qt command line
     * semantics: the tokens with the registered QuasarApp single dash option
     * names ("-verbose") are mapped to the long option form ("--verbose"),
     * the other tokens are passed to the parser as they are, the
     * "--option value" and "--option=value" forms are supported, the "--"
     * argument ends the options parsing and the unknown options or the
     * missing option values fail the parsing with the QCommandLineParser
     * error message. The parser runs in the
     * QCommandLineParser::ParseAsLongOptions single dash word option mode
     * (the mode the Qt tools - uic, rcc - parse their arguments with): an
     * unknown single dash token is reported as the unknown option with the
     * name the user typed it ("-hos" -> "Unknown option 'hos'."), the
     * compacted short option form of the default Qt parsing mode ("-abc" is
     * "-a -b -c") is not accepted (the issue #95 of mr.spawner). The parsed
     * options and the positional arguments (stored
     * with the empty value) are stored in the static params map and the
     * positional arguments are stored in the command line order in the
     * parsedPositionalArguments list.
     * @param paramsArray This is the input array of the raw parameters.
     * @param availableOptions This is the list of the available options for check.
     * @param positionalArguments This is the list of the available positional
     *  arguments (the Qt QCommandLineParser::addPositionalArgument
     *  equivalent) that are registered in the parser for the help message.
     * @return true if all input options are parsed correctly else false.
     */
    static bool parseWithQCommandLineParser(const QStringList& paramsArray,
                                            const QList<QCommandLineOption> &availableOptions,
                                            const QList<PositionalArgument> &positionalArguments);

    /**
     * @brief Traverse @a params and output its content (all the working
     *    options) to stdout in the form of option-value groups at the
     *    debug verbose level (-verbose 3).
     */
    static void printWorkingOptions();

    /// @brief params This is the static map with all parsed key-value input arguments.
    static QMap<QString, QString> params;

    /// @brief inputOptions This is the static list of the available input options that was parsed in the parseParams method.
    static QList<QCommandLineOption> inputOptions;

    /// @brief parsedPositionalArguments This is the static list of the positional arguments of the last parseParams call in the command line order.
    static QStringList parsedPositionalArguments;

    /// @brief userHelpText This is the static help message of the current parsing context, generated with the Qt QCommandLineParser::helpText method in the parseWithQCommandLineParser method.
    static QString userHelpText;

    /// @brief appPath This is the static path of the current executable file.
    static QString appPath;

    /// @brief appName This is the static name of the current executable file.
    static QString appName;

};
}

#endif // PARAMS_H
