/*
 * Copyright (C) 2018-2027 QuasarApp.
 * Distributed under the lgplv3 software license, see the accompanying
 * Everyone is permitted to copy and distribute verbatim copies
 * of this license document, but changing it is not allowed.
*/

#ifndef OPTIONSPARSERTEST_H
#define OPTIONSPARSERTEST_H

#include "test.h"

#include <QtTest>

/**
 * @brief The OptionsParserTest class tests the QuasarAppUtils::Params
 *  command line options parser that is based on the Qt QCommandLineParser
 *  backend and the standard Qt QCommandLineOption option descriptions
 *  (issue #85: the QuasarAppUtils::OptionData class was removed).
 */
class OptionsParserTest: public Test
{
public:
    OptionsParserTest() = default;
    ~OptionsParserTest() override = default;

    void test() override;

protected:
    // the value option parsing forms of the QCommandLineOption backend.
    void testValueOptionForms();
    // a QCommandLineOption without a value name is a boolean flag.
    void testBooleanFlagOption();
    // an option can have several names, every name is accepted.
    void testMultiNameOptions();
    // the unknown options are rejected by the parser.
    void testUnknownOptionsRejected();
    // the missing option values fail the parsing.
    void testMissingValueRejected();
    // the repeated option: the last value wins.
    void testRepeatedOptionLastValueWins();
    // the option values can look like options or negative numbers.
    void testValueLookingLikeOption();
    // the positional arguments and the "--" end of options separator.
    void testPositionalArgumentsAndDoubleDash();
    // the base options of the library (availableArguments).
    void testAvailableArgumentsOptions();
    // the help generation from the QCommandLineOption list.
    void testHelpGeneration();
    // the context dependent help workflow of the Qt QCommandLineParser
    // helpText example (the two step parsing with the positional arguments).
    void testContextDependentHelp();

};

#endif // OPTIONSPARSERTEST_H