/*
 * Copyright (C) 2018-2027 QuasarApp.
 * Distributed under the lgplv3 software license, see the accompanying
 * Everyone is permitted to copy and distribute verbatim copies
 * of this license document, but changing it is not allowed.
*/

#include "optionsParserTest.h"

#include <QCommandLineOption>

#include <Params/params.h>

using namespace QuasarAppUtils;

void OptionsParserTest::test() {
    testValueOptionForms();
    testBooleanFlagOption();
    testMultiNameOptions();
    testUnknownOptionsRejected();
    testMissingValueRejected();
    testRepeatedOptionLastValueWins();
    testValueLookingLikeOption();
    testPositionalArgumentsAndDoubleDash();
    testAvailableArgumentsOptions();
    testHelpGeneration();
    testContextDependentHelp();
}

void OptionsParserTest::testValueOptionForms() {
    // the value option is described with the standard Qt QCommandLineOption
    // class (issue #85): the option name has no dash and the option takes
    // a value (the value name is not empty).
    const QList<QCommandLineOption> options{
        QCommandLineOption(QStringLiteral("myOption"),
                           QStringLiteral("value"),
                           QStringLiteral("Test option"))};

    // the QuasarApp single dash form of the option.
    QVERIFY(Params::parseParams(QStringList{"-myOption", "hello"}, options));
    QCOMPARE(Params::getArg("myOption"), QString("hello"));
    QVERIFY(Params::isEndable("myOption"));

    // the Qt double dash form with a separate value.
    QVERIFY(Params::parseParams(QStringList{"--myOption", "world"}, options));
    QCOMPARE(Params::getArg("myOption"), QString("world"));

    // the double dash form with the equals separator.
    QVERIFY(Params::parseParams(QStringList{"--myOption=equal"}, options));
    QCOMPARE(Params::getArg("myOption"), QString("equal"));

    // the single dash form with the equals separator is accepted as well.
    QVERIFY(Params::parseParams(QStringList{"-myOption=equal2"}, options));
    QCOMPARE(Params::getArg("myOption"), QString("equal2"));

    // the empty value is stored as the empty string.
    QVERIFY(Params::parseParams(QStringList{"--myOption="}, options));
    QCOMPARE(Params::getArg("myOption"), QString(""));
}

void OptionsParserTest::testBooleanFlagOption() {
    // a QCommandLineOption without a value name is a boolean flag that
    // takes no value (the removed OptionData class had no such
    // distinction, see issue #85).
    QCommandLineOption flagOption(QStringLiteral("flagOption"));
    flagOption.setDescription(QStringLiteral("Flag option"));

    QVERIFY(Params::parseParams(QStringList{"-flagOption"},
                                QList<QCommandLineOption>{flagOption}));
    QVERIFY(Params::isEndable("flagOption"));
    QCOMPARE(Params::getArg("flagOption"), QString(""));
    QCOMPARE(Params::size(), 1);

    // the flag does not consume the next token, it stays a positional
    // argument.
    QVERIFY(Params::parseParams(QStringList{"-flagOption", "positional"},
                                QList<QCommandLineOption>{flagOption}));
    QVERIFY(Params::isEndable("flagOption"));
    QCOMPARE(Params::getArg("flagOption"), QString(""));
    QVERIFY(Params::isEndable("positional"));
    QCOMPARE(Params::size(), 2);

    // the double dash form of the flag works the same way.
    QVERIFY(Params::parseParams(QStringList{"--flagOption"},
                                QList<QCommandLineOption>{flagOption}));
    QVERIFY(Params::isEndable("flagOption"));
    QCOMPARE(Params::size(), 1);
}

void OptionsParserTest::testMultiNameOptions() {
    // one QCommandLineOption can have several names; the option is
    // registered in the parser once and every name is mapped to it.
    const QCommandLineOption aliasOption(QStringList{QStringLiteral("alias1"),
                                                     QStringLiteral("alias2")},
                                         QStringLiteral("value"),
                                         QStringLiteral("Option with two names"));
    const QList<QCommandLineOption> options{aliasOption};

    QVERIFY(Params::parseParams(QStringList{"-alias2", "value"}, options));
    QCOMPARE(Params::getArg("alias2"), QString("value"));
    // the QCommandLineParser::isSet method matches an option by any of its
    // names, so all names of a used option are stored with the same value.
    QCOMPARE(Params::getArg("alias1"), QString("value"));

    QVERIFY(Params::parseParams(QStringList{"--alias1", "value2"}, options));
    QCOMPARE(Params::getArg("alias1"), QString("value2"));
    QCOMPARE(Params::getArg("alias2"), QString("value2"));
}

void OptionsParserTest::testUnknownOptionsRejected() {
    // the unknown options are rejected by the QCommandLineParser in the
    // single dash and the double dash forms.
    QVERIFY(!Params::parseParams(QStringList{"-unknownOption", "value"}));
    QVERIFY(!Params::parseParams(QStringList{"--unknownOption", "value"}));

    // after the "--" separator everything is positional, the unknown
    // options are not rejected.
    QVERIFY(Params::parseParams(QStringList{"--", "-unknownOption"}));
    QVERIFY(Params::isEndable("-unknownOption"));
    QCOMPARE(Params::getArg("-unknownOption"), QString(""));
}

void OptionsParserTest::testMissingValueRejected() {
    // the base options without a value at the end of the list must fail.
    QVERIFY(!Params::parseParams(QStringList{"-verbose"}));
    QVERIFY(!Params::parseParams(QStringList{"-fileLog"}));

    // the user option without a value must fail as well.
    const QList<QCommandLineOption> options{
        QCommandLineOption(QStringLiteral("myOption"),
                           QStringLiteral("value"),
                           QStringLiteral("Test option"))};
    QVERIFY(!Params::parseParams(QStringList{"-myOption"}, options));
    QVERIFY(!Params::parseParams(QStringList{"--myOption"}, options));
}

void OptionsParserTest::testRepeatedOptionLastValueWins() {
    // an option can be repeated, the last value wins and the option is
    // stored once.
    QVERIFY(Params::parseParams(QStringList{"-verbose", "1", "-verbose", "3"}));
    QCOMPARE(Params::getArg("verbose"), QString("3"));
    QCOMPARE(Params::size(), 1);
}

void OptionsParserTest::testValueLookingLikeOption() {
    // the QCommandLineParser consumes the next argument as the option
    // value as it is, a value can look like an option. The value token
    // that is the name of a registered option is transformed to the
    // double dash form by the QuasarApp single dash mapping.
    QVERIFY(Params::parseParams(QStringList{"-fileLog", "-verbose"}));
    QCOMPARE(Params::getArg("fileLog"), QString("--verbose"));

    // the equals form is not transformed, the value is kept as it is.
    QVERIFY(Params::parseParams(QStringList{"-fileLog=-verbose"}));
    QCOMPARE(Params::getArg("fileLog"), QString("-verbose"));

    // a negative number can be used as an option value.
    QVERIFY(Params::parseParams(QStringList{"-verbose", "-1"}));
    QCOMPARE(Params::getArg("verbose"), QString("-1"));
}

void OptionsParserTest::testPositionalArgumentsAndDoubleDash() {
    // the "--" argument ends the options parsing, everything after it is
    // a positional argument (not converted to the option form).
    QVERIFY(Params::parseParams(QStringList{"first", "--", "-second", "third"}));
    QVERIFY(Params::isEndable("first"));
    QVERIFY(Params::isEndable("-second"));
    QVERIFY(Params::isEndable("third"));
    QCOMPARE(Params::size(), 3);

    // the parsed positional arguments are returned in the command line
    // order (the Qt QCommandLineParser::positionalArguments equivalent),
    // even if they are not registered with a description.
    QCOMPARE(Params::positionalArguments(), (QStringList{"first", "-second", "third"}));

    // the positional arguments and the options can be mixed.
    QVERIFY(Params::parseParams(QStringList{"pos1", "-verbose", "2", "--", "-pos2"}));
    QCOMPARE(Params::getArg("verbose"), QString("2"));
    QVERIFY(Params::isEndable("pos1"));
    QVERIFY(Params::isEndable("-pos2"));
    QCOMPARE(Params::size(), 3);
    QCOMPARE(Params::positionalArguments(), (QStringList{"pos1", "-pos2"}));
}

void OptionsParserTest::testAvailableArgumentsOptions() {
    // the base options of the library are returned as the standard Qt
    // QCommandLineOption list (issue #85).
    const QList<QCommandLineOption> arguments = Params::availableArguments();

    QStringList names;
    for (const QCommandLineOption &option : arguments) {
        names.append(option.names());
    }

    QVERIFY(names.contains("verbose"));
    QVERIFY(names.contains("fileLog"));

    // the returned options are directly usable for the parsing.
    QVERIFY(Params::parseParams(QStringList{"-verbose", "3", "-fileLog", "/tmp/test.log"},
                                arguments));
    QCOMPARE(Params::getArg("verbose"), QString("3"));
    QCOMPARE(Params::getArg("fileLog"), QString("/tmp/test.log"));
}

void OptionsParserTest::testHelpGeneration() {
    // the help message is generated with the Qt QCommandLineParser::
    // helpText method: the complete help information of the current
    // parsing context (the usage line, the "Options:" section with the
    // registered options and the "Arguments:" section with the registered
    // positional arguments).
    QCommandLineOption helpOption(QStringLiteral("helpOption"));
    helpOption.setDescription(QStringLiteral("Help option"));
    helpOption.setValueName(QStringLiteral("v"));

    QCommandLineOption helpFlag(QStringLiteral("helpFlag"));
    helpFlag.setDescription(QStringLiteral("Help flag"));

    QCommandLineOption aliasOption(QStringList{QStringLiteral("alias1"),
                                               QStringLiteral("alias2")});
    aliasOption.setDescription(QStringLiteral("Alias option"));
    aliasOption.setValueName(QStringLiteral("value"));

    const QList<QCommandLineOption> options{helpOption, helpFlag, aliasOption};

    QVERIFY(Params::parseParams(QStringList{"-helpOption", "1", "-helpFlag"},
                                options));

    // the main help message of the parsed options (the user options and
    // the base options of the library in the "Options:" section of the
    // Qt help text): the option with a value is shown with the value name
    // placeholder, the boolean flag has no placeholder and the names of a
    // multi name option are joined with a comma. The help text lines can
    // be wrapped by the Qt helpText method (the long option value names
    // widen the description column), so the whitespace of the help text
    // is normalized before the description checks.
    const QString help = Params::getHelp().simplified();
    QVERIFY(help.contains(QStringLiteral("Usage:")));
    QVERIFY(help.contains(QStringLiteral("Options:")));
    QVERIFY(help.contains(QStringLiteral("--helpOption <v>")));
    QVERIFY(help.contains(QStringLiteral("Help option")));
    QVERIFY(help.contains(QStringLiteral("--helpFlag")));
    QVERIFY(help.contains(QStringLiteral("Help flag")));
    QVERIFY(help.contains(QStringLiteral("--alias1, --alias2 <value>")));
    QVERIFY(help.contains(QStringLiteral("Alias option")));

    // the base options of the library are part of the help message too.
    QVERIFY(help.contains(QStringLiteral("--verbose")));
    QVERIFY(help.contains(QStringLiteral("--fileLog")));

    // the help about the used input options (the options that were used
    // on the command line) is generated with the helpText method as well.
    const QString inputOptionsHelp = Params::getHelpOfInputOptions().simplified();
    QVERIFY(inputOptionsHelp.contains(QStringLiteral("Options:")));
    QVERIFY(inputOptionsHelp.contains(QStringLiteral("--helpOption <v>")));
    QVERIFY(inputOptionsHelp.contains(QStringLiteral("--helpFlag")));
    QVERIFY(!inputOptionsHelp.contains(QStringLiteral("--alias1")));
    QVERIFY(!inputOptionsHelp.contains(QStringLiteral("--verbose")));
}

void OptionsParserTest::testContextDependentHelp() {
    // the Qt way of the context dependent help (the helpText example of the
    // Qt QCommandLineParser documentation): the command line is parsed in
    // two steps - the first parse collects the command positional argument
    // and the second parse registers the command specific options and
    // positional arguments and regenerates the context dependent help
    // message (the QCommandLineParser::helpText output of the new context).

    // the first context: only the "command" positional argument is known.
    const QList<QCommandLineOption> firstOptions{
        QCommandLineOption(QStringLiteral("myOption"),
                           QStringLiteral("v"),
                           QStringLiteral("First context option"))};
    const QList<PositionalArgument> commandArg{
        {QStringLiteral("command"), QStringLiteral("The command to execute."), QString()}};

    QVERIFY(Params::parseParams(QStringList{QStringLiteral("resize"),
                                            QStringLiteral("-myOption"),
                                            QStringLiteral("first")},
                                firstOptions, commandArg));

    // the parsed positional arguments are available in the command line
    // order, so the command can be selected as in the Qt example.
    const QStringList args = Params::positionalArguments();
    const QString command = args.isEmpty() ? QString() : args.first();
    QCOMPARE(command, QString("resize"));

    // the help message of the first context contains the "command"
    // argument in the "Arguments:" section of the Qt help text (the
    // whitespace of the help text is normalized because the Qt helpText
    // method can wrap the long lines).
    const QString firstHelp = Params::getHelp().simplified();
    QVERIFY(firstHelp.contains(QStringLiteral("Arguments:")));
    QVERIFY(firstHelp.contains(QStringLiteral("command")));
    QVERIFY(firstHelp.contains(QStringLiteral("The command to execute.")));
    QVERIFY(!firstHelp.contains(QStringLiteral("resize [resize_options]")));

    // the second context: the "resize" command specific option and
    // positional argument (as in the Qt example).
    const QList<QCommandLineOption> resizeOptions{
        QCommandLineOption(QStringLiteral("size"),
                           QStringLiteral("New size."),
                           QStringLiteral("new_size"))};
    const QList<PositionalArgument> resizeArg{
        {QStringLiteral("resize"), QStringLiteral("Resize the object to a new size."),
         QStringLiteral("resize [resize_options]")}};

    QVERIFY(Params::parseParams(QStringList{QStringLiteral("resize"),
                                            QStringLiteral("-size"),
                                            QStringLiteral("100"),
                                            QStringLiteral("-verbose"),
                                            QStringLiteral("2")},
                                resizeOptions, resizeArg));
    QCOMPARE(Params::getArg("size"), QString("100"));

    // the help message of the second context is the context dependent
    // help: the "resize" argument with the syntax placeholder in the usage
    // line and the "resize" option, the state of the first context is not
    // leaked into the new one.
    const QString secondHelp = Params::getHelp().simplified();
    QVERIFY(secondHelp.contains(QStringLiteral("Arguments:")));
    QVERIFY(secondHelp.contains(QStringLiteral("resize [resize_options]")));
    QVERIFY(secondHelp.contains(QStringLiteral("Resize the object to a new size.")));
    QVERIFY(!secondHelp.contains(QStringLiteral("The command to execute.")));
    QVERIFY(secondHelp.contains(QStringLiteral("--size <new_size>")));
    QVERIFY(!secondHelp.contains(QStringLiteral("--myOption")));
    QVERIFY(secondHelp.contains(QStringLiteral("--verbose")));

    // the used input options of the first context are not leaked into the
    // help of the second context either.
    const QString secondInputOptions = Params::getHelpOfInputOptions().simplified();
    QVERIFY(secondInputOptions.contains(QStringLiteral("--size <new_size>")));
    QVERIFY(secondInputOptions.contains(QStringLiteral("--verbose")));
    QVERIFY(!secondInputOptions.contains(QStringLiteral("--myOption")));
}
