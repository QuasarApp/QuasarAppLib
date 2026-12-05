/*
 * Copyright (C) 2018-2027 QuasarApp.
 * Distributed under the lgplv3 software license, see the accompanying
 * Everyone is permitted to copy and distribute verbatim copies
 * of this license document, but changing it is not allowed.
*/

#include <QtTest>

#include "globalUtilsTest.h"
#include "localesTest.h"
#include "paramsTest.h"
#include "optionsParserTest.h"
#include "settingsTest.h"
#include "configTest.h"

#define TestCase(name, testClass) \
    void name() { \
    initTest(new testClass()); \
    }

/**
 * @brief The testQuasarApp class is the main test runner of the
 *  QuasarAppLib unit test suite. Each slot starts one unit test class
 *  from the units directory.
 */
class testQuasarApp : public QObject
{
    Q_OBJECT
public:
    testQuasarApp();

    ~testQuasarApp();

private slots:
    // BEGIN TESTS CASES

    TestCase(globalUtilsTest, GlobalUtilsTest);
    TestCase(paramsTest, ParamsTest);
    TestCase(optionsParserTest, OptionsParserTest);
    TestCase(settingsTest, SettingsTest);
    TestCase(localesTest, LocalesTest);
    TestCase(configTest, ConfigTest);

    // END TEST CASES

private:
    void initTest(Test* test);

    QCoreApplication *_app = nullptr;

};

testQuasarApp::testQuasarApp() {

    // the QCoreApplication instance is created with a non empty arguments
    // list: the Qt QCommandLineParser::helpText method reads the
    // executable name from the QCoreApplication::arguments method for the
    // usage line of the help text and it requires a non empty arguments
    // list (the Params::getHelp message is generated with the helpText
    // method). The QCoreApplication keeps the pointer to the argv array
    // (it does not copy it), so the argc and the argv array have the
    // static storage duration and stay alive for the whole test run.
    static int argc = 1;
    static char app_name[] = "QuasarAppLibTest";
    static char *argv[] = {app_name, nullptr};

    _app = new QCoreApplication(argc, argv);
    QCoreApplication::setApplicationName("QuasarAppLibTest");
    QCoreApplication::setOrganizationName("QuasarApp");

}

testQuasarApp::~testQuasarApp() {
    delete _app;
}

void testQuasarApp::initTest(Test *test) {
    QTimer::singleShot(0, this, [this, test]() {
        test->test();
        delete test;
        _app->exit(0);
    });

    _app->exec();
}

QTEST_APPLESS_MAIN(testQuasarApp)

#include "tst_quasarapp.moc"
