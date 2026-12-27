/*
 * Copyright (C) 2018-2026 QuasarApp.
 * Distributed under the lgplv3 software license, see the accompanying
 * Everyone is permitted to copy and distribute verbatim copies
 * of this license document, but changing it is not allowed.
*/

#include "paramsTest.h"

#include <QStringList>
#include <QCommandLineOption>

#include <Params/params.h>

using namespace QuasarAppUtils;

namespace {

// The message handler of the testParseParamsSingleDashUnknownOptionIsNamed
// test: it collects the qCritical messages of the parseParams method (the
// QCommandLineParser error text of the failed parse) into the buffer the
// pointer names. QtMessageHandler is a function pointer type, so the
// handler can not capture the buffer (a capturing lambda does not convert
// to it).
QString *capturedCriticalMessages = nullptr;

void captureCriticalMessage(QtMsgType type, const QMessageLogContext &,
                            const QString &message) {
    if (type == QtCriticalMsg && capturedCriticalMessages != nullptr) {
        *capturedCriticalMessages += message;
    }
}

} // namespace

void ParamsTest::test() {
    testVerboseParsing();
    testCustomOptions();
    testMissingValue();
    testFlagOption();
    testSetGetArg();
    testSetEnable();
    testAvailableArguments();
    testExecutablePath();
    testHelp();
    testClearParsedData();

    // The unit tests of the parseParams method (QCommandLineParser based).
    testParseParamsEmptyInput();
    testParseParamsPositionalArguments();
    testParseParamsDoubleDashSyntax();
    testParseParamsArgcArgvOverloads();
    testParseParamsUnknownOption();
    testParseParamsMissingValue();
    testParseParamsValueLookingLikeOption();
    testParseParamsDuplicateOption();
    testParseParamsAliasNames();
    testParseParamsEndOfOptions();
    testParseParamsSingleDashUnknownOptionIsNamed();
}

void ParamsTest::testVerboseParsing() {
    QVERIFY(Params::parseParams(QStringList{"-verbose", "3"}));
    QCOMPARE(Params::getArg("verbose"), QString("3"));
    QCOMPARE(Params::getVerboseLvl(), VerboseLvl::Debug);
    QVERIFY(Params::isDebug());
    QCOMPARE(Params::size(), 1);
    QCOMPARE(Params::getUserParamsMap().value("verbose"), QString("3"));

    QVERIFY(Params::parseParams(QStringList{"-verbose", "1"}));
    QCOMPARE(Params::getVerboseLvl(), VerboseLvl::Warning);
    QVERIFY(!Params::isDebug());
}

void ParamsTest::testCustomOptions() {
    // The available options are described with the standard Qt
    // QCommandLineOption class (issue #85: the QuasarAppUtils::OptionData
    // class was removed from the library).
    const QList<QCommandLineOption> options{
        QCommandLineOption(QStringLiteral("myOption"),
                           QStringLiteral("value"),
                           QStringLiteral("Test option"))};

    QVERIFY(Params::parseParams(QStringList{"-myOption", "hello"}, options));
    QCOMPARE(Params::getArg("myOption"), QString("hello"));
    QVERIFY(Params::isEndable("myOption"));

    // the option name and the value can be joined with the equal sign.
    QVERIFY(Params::parseParams(QStringList{"-myOption=hello2"}, options));
    QCOMPARE(Params::getArg("myOption"), QString("hello2"));
}

void ParamsTest::testMissingValue() {
    // an option without a value at the end of the argument list must fail.
    QVERIFY(!Params::parseParams(QStringList{"-verbose"}));
}

void ParamsTest::testFlagOption() {
    // a QCommandLineOption without a value name is a boolean flag that
    // takes no value (the OptionData arguments string of the removed
    // OptionData class had no such distinction).
    QCommandLineOption flagOption(QStringLiteral("flagOption"));
    flagOption.setDescription(QStringLiteral("Flag option"));

    QVERIFY(Params::parseParams(QStringList{"-flagOption"},
                                QList<QCommandLineOption>{flagOption}));
    QVERIFY(Params::isEndable("flagOption"));
    QCOMPARE(Params::getArg("flagOption"), QString(""));
}

void ParamsTest::testSetGetArg() {
    Params::setArg("testKey", "testValue");
    QCOMPARE(Params::getArg("testKey"), QString("testValue"));

    // the default value is returned if the key does not exist.
    QCOMPARE(Params::getArg("notExistsKey", "defaultValue"), QString("defaultValue"));
    QCOMPARE(Params::getArg("notExistsKey"), QString(""));
}

void ParamsTest::testSetEnable() {
    Params::setEnable("enableKey", true);
    QVERIFY(Params::isEndable("enableKey"));

    Params::setEnable("enableKey", false);
    QVERIFY(!Params::isEndable("enableKey"));
}

void ParamsTest::testAvailableArguments() {
    auto arguments = Params::availableArguments();
    QVERIFY(arguments.size() > 0);

    QStringList names;
    for (const auto &option : arguments) {
        // the QCommandLineOption names do not contain the leading dash.
        const QStringList optionNames = option.names();
        for (const QString &name : optionNames) {
            names.append(name);
        }
    }

    QVERIFY(names.contains("verbose"));
    QVERIFY(names.contains("fileLog"));
}

void ParamsTest::testExecutablePath() {
    QVERIFY(Params::parseParams(QStringList{"-verbose", "2"}));
    QVERIFY(!Params::getCurrentExecutable().isEmpty());
    QVERIFY(!Params::getCurrentExecutableDir().isEmpty());
}

void ParamsTest::testHelp() {
    QVERIFY(Params::parseParams(QStringList{"-verbose", "2"}));

    // the help must contain the base options group.
    QVERIFY(Params::getHelp().size() > 0);

    // after parsing of user options the input options help section
    // must be available.
    const QList<QCommandLineOption> options{
        QCommandLineOption(QStringLiteral("helpOption1"),
                           QStringLiteral("v"),
                           QStringLiteral("Option 1")),
        QCommandLineOption(QStringLiteral("helpOption2"),
                           QStringLiteral("v"),
                           QStringLiteral("Option 2"))};

    QVERIFY(Params::parseParams(QStringList{"-helpOption1", "1", "-helpOption2", "2"}, options));
    QVERIFY(Params::getHelpOfInputOptions().size() > 0);

    // showHelp must not crash (prints the help to the console).
    Params::showHelp();
}

void ParamsTest::testClearParsedData() {
    Params::setArg("tempKey", "tempValue");
    QVERIFY(Params::size() > 0);

    Params::clearParsedData();
    QCOMPARE(Params::size(), 0);
    QCOMPARE(Params::getArg("tempKey"), QString(""));
}

void ParamsTest::testParseParamsEmptyInput() {
    // an empty parameter list is parsed successful and stores nothing.
    QVERIFY(Params::parseParams(QStringList{}));
    QCOMPARE(Params::size(), 0);
    QVERIFY(Params::getUserParamsMap().isEmpty());
}

void ParamsTest::testParseParamsPositionalArguments() {
    // an argument without the leading dash is stored as a positional
    // argument with the empty value.
    QVERIFY(Params::parseParams(QStringList{"hello"}));
    QVERIFY(Params::isEndable("hello"));
    QCOMPARE(Params::getArg("hello"), QString(""));
    QCOMPARE(Params::size(), 1);

    // the positional arguments can be mixed with the options.
    QVERIFY(Params::parseParams(QStringList{"file.txt", "-verbose", "1"}));
    QCOMPARE(Params::getArg("verbose"), QString("1"));
    QVERIFY(Params::isEndable("file.txt"));
    QCOMPARE(Params::size(), 2);
}

void ParamsTest::testParseParamsDoubleDashSyntax() {
    // the standard double dash (long option) syntax of the
    // QCommandLineParser is supported as well.
    QVERIFY(Params::parseParams(QStringList{"--verbose", "3"}));
    QCOMPARE(Params::getArg("verbose"), QString("3"));

    QVERIFY(Params::parseParams(QStringList{"--verbose=2"}));
    QCOMPARE(Params::getArg("verbose"), QString("2"));
}

void ParamsTest::testParseParamsArgcArgvOverloads() {
    // the const C-style overload reads everything after the executable name.
    const char *constArgv[] = {"test", "-verbose", "3"};
    QVERIFY(Params::parseParams(3, constArgv));
    QCOMPARE(Params::getArg("verbose"), QString("3"));

    // the mutable C-style overload must behave the same way.
    char *argv[] = {const_cast<char *>("test"),
                    const_cast<char *>("-verbose"),
                    const_cast<char *>("2")};
    QVERIFY(Params::parseParams(3, argv));
    QCOMPARE(Params::getArg("verbose"), QString("2"));
}

void ParamsTest::testParseParamsUnknownOption() {
    // the unknown options are rejected by the QCommandLineParser
    // in the single dash and the double dash forms.
    QVERIFY(!Params::parseParams(QStringList{"-unknownOption", "value"}));
    QVERIFY(!Params::parseParams(QStringList{"--unknownOption", "value"}));
}

void ParamsTest::testParseParamsMissingValue() {
    // the base option without a value at the end of the list must fail.
    QVERIFY(!Params::parseParams(QStringList{"-fileLog"}));

    // the user option without a value must fail as well.
    const QList<QCommandLineOption> options{
        QCommandLineOption(QStringLiteral("myOption"),
                           QStringLiteral("value"),
                           QStringLiteral("Test option"))};
    QVERIFY(!Params::parseParams(QStringList{"-myOption"}, options));
}

void ParamsTest::testParseParamsValueLookingLikeOption() {
    // the QCommandLineParser consumes the next argument as the option value
    // as it is, a value can look like an option. The "-verbose" value is a
    // registered option name, so it is mapped to the double dash form by
    // the parser path.
    QVERIFY(Params::parseParams(QStringList{"-fileLog", "-verbose"}));
    QCOMPARE(Params::getArg("fileLog"), QString("--verbose"));

    // the same for the equals form of the option.
    QVERIFY(Params::parseParams(QStringList{"-fileLog=-verbose"}));
    QCOMPARE(Params::getArg("fileLog"), QString("-verbose"));

    // a negative number can be used as an option value.
    QVERIFY(Params::parseParams(QStringList{"-verbose", "-1"}));
    QCOMPARE(Params::getArg("verbose"), QString("-1"));
}

void ParamsTest::testParseParamsDuplicateOption() {
    // an option can be repeated, the last value wins.
    QVERIFY(Params::parseParams(QStringList{"-verbose", "1", "-verbose", "3"}));
    QCOMPARE(Params::getArg("verbose"), QString("3"));
    QCOMPARE(Params::size(), 1);
}

void ParamsTest::testParseParamsAliasNames() {
    // one option can have several names, each name is parsed to
    // its own key in the params map.
    const QCommandLineOption aliasOption(QStringList{QStringLiteral("alias1"),
                                                     QStringLiteral("alias2")},
                                         QStringLiteral("value"),
                                         QStringLiteral("Option with two names"));

    QVERIFY(Params::parseParams(QStringList{"-alias2", "value"},
                                QList<QCommandLineOption>{aliasOption}));
    QCOMPARE(Params::getArg("alias2"), QString("value"));

    QVERIFY(Params::parseParams(QStringList{"-alias1", "value2"},
                                QList<QCommandLineOption>{aliasOption}));
    QCOMPARE(Params::getArg("alias1"), QString("value2"));
}

void ParamsTest::testParseParamsEndOfOptions() {
    // the double dash ends the options parsing, everything after it
    // is treated as a positional argument (not converted to the option form).
    QVERIFY(Params::parseParams(QStringList{"first", "--", "-second", "third"}));
    QVERIFY(Params::isEndable("first"));
    QVERIFY(Params::isEndable("-second"));
    QVERIFY(Params::isEndable("third"));
    QCOMPARE(Params::size(), 3);
}

void ParamsTest::testParseParamsSingleDashUnknownOptionIsNamed() {
    // The single dash word option mode of the QCommandLineParser is the
    // ParseAsLongOptions mode (the mode the Qt tools - uic, rcc - parse
    // their arguments with, issue #95 of mr.spawner): a single dash token
    // that is not the name of a registered option is the unknown option
    // with the name the user typed it, it is not split into its characters
    // by the default ParseAsCompactedShortOptions mode. The unknown option
    // error is the native QCommandLineParser error text of the Qt library.
    const QList<QCommandLineOption> options{
        QCommandLineOption(QStringList{QStringLiteral("m"), QStringLiteral("model")},
                           QStringLiteral("name"),
                           QStringLiteral("The model.")),
        QCommandLineOption(QStringList{QStringLiteral("t"), QStringLiteral("task")},
                           QStringLiteral("text"),
                           QStringLiteral("The task."))};

    // The message handler collects the QCommandLineParser error text the
    // parseParams method reports with the qCritical message on the failed
    // parse (the handler is restored right after the parse call).
    QString criticalMessages;
    capturedCriticalMessages = &criticalMessages;

    // the unknown single dash option is reported with its own name (the
    // "-hos" token is the unknown option "hos"), not with the character
    // list of the compacted short option mode ("Unknown options: o, s.").
    qInstallMessageHandler(captureCriticalMessage);
    const bool hosParsed = Params::parseParams(QStringList{"-hos", "x"}, options);
    qInstallMessageHandler(nullptr);
    capturedCriticalMessages = nullptr;
    QVERIFY(!hosParsed);
    QVERIFY2(criticalMessages.contains(QLatin1String("Unknown option 'hos'.")),
             qPrintable(QStringLiteral("The '-hos' token was not reported as the unknown "
                                       "option 'hos': %1").arg(criticalMessages)));

    // the two unknown options of the command line are listed by their
    // names (the plural QCommandLineParser error text).
    criticalMessages.clear();
    capturedCriticalMessages = &criticalMessages;
    qInstallMessageHandler(captureCriticalMessage);
    const bool bothParsed = Params::parseParams(QStringList{"-hos", "-bogus2"}, options);
    qInstallMessageHandler(nullptr);
    capturedCriticalMessages = nullptr;
    QVERIFY(!bothParsed);
    QVERIFY2(criticalMessages.contains(QLatin1String("Unknown options: hos, bogus2.")),
             qPrintable(QStringLiteral("The '-hos -bogus2' tokens were not reported as the "
                                       "unknown options 'hos, bogus2': %1")
                                    .arg(criticalMessages)));

    // the compacted short option form is not an option of the run: the
    // "-mfoo" token is the unknown option "mfoo" (in the default compacted
    // short option mode it would be the "-m" option with the value "foo").
    QVERIFY(!Params::parseParams(QStringList{"-mfoo"}, options));

    // a multi character single dash typo is the unknown option it names
    // ("taks" instead of "task"), not the "-t" option with the attached
    // value "aks".
    QVERIFY(!Params::parseParams(QStringList{"-taks", "fix the bug"}, options));

    // the two value forms of an option and the short name keep working.
    QVERIFY(Params::parseParams(QStringList{"-m", "foo"}, options));
    QCOMPARE(Params::getArg("model"), QString("foo"));
    QVERIFY(Params::parseParams(QStringList{"-m=foo"}, options));
    QCOMPARE(Params::getArg("model"), QString("foo"));
    QVERIFY(Params::parseParams(QStringList{"-t", "fix"}, options));
    QCOMPARE(Params::getArg("task"), QString("fix"));
}
