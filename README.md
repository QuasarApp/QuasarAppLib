# QuasarAppLib
Global functions used in applications QuasarApp.
This lib include include next modules:

* Locales - This module use for parse local files. This module allows you to work with translations. 
* Params - This module use for parese app params and create log.
* Settings - This is a module that allows you to work with application settings. It
  also includes the Config class - a Settings implementation that takes into account
  the command-line arguments that had been read.
* Global - This module contains other global functions.

### The Config class

The Config class is a Settings implementation that resolves the value of a
setting with the priority: **command line > config file > default value**.
The command line is parsed with the Params class, so all the
command-line parsing logic is already implemented in the Params module.

```cpp
#include <quasarapp.h>

QCoreApplication app(argc, argv);
QCoreApplication::setApplicationName("MyApp");
QCoreApplication::setOrganizationName("MyOrg");

QList<QCommandLineOption> options;
options.append(QCommandLineOption("verbose", "level", "Shows debug log"));

QuasarAppUtils::Config config(argc, argv, options);

// command line > config file > default value
int level = config.getValue("verbose").toInt();
```

### Migration note: OptionData was removed (issue #85)

The `QuasarAppUtils::OptionData` class and the `OptionsDataList` type were
removed from the library. The command-line options are now described with
the standard Qt `QCommandLineOption` class:

- `QuasarAppUtils::Params::parseParams(...)` and the `Config` constructor
  take a `QList<QCommandLineOption>` argument instead of an
  `OptionsDataList`.
- The option names in `QCommandLineOption` must not start with a dash
  (`QCommandLineOption("verbose", ...)`); the QuasarApp single dash form
  (`-verbose`) on the command line and the standard Qt double dash form
  (`--verbose`) are both accepted.
- An option without a value name (`QCommandLineOption("flag")`) is a
  boolean flag that takes no value; an option with a value name
  (`QCommandLineOption("file", "path", "The file")`) requires a value.
- The `deprecatedMsg` / `removed` states of the removed `OptionData` class
  are no longer supported, and the option `example` string is no longer a
  part of the generated help message.


## Build


 * git clone https://github.com/QuasarApp/QuasarAppLib.git
 * git submodule update --init --recursive
 * cd QuasarAppLib
 * cmake -DCMAKE_PREFIX_PATH=Your/Qt/Dir/Path .  
 * make -j8
 * make test #(for testing)


### Available build options:

```cmake
option(QA_DISABLE_LOG "Disabled all logs (force sets verbose to 0)" OFF)
option(QA_TESTS "Enable or disable tests of the QuasarApp library" ON)
```

## Testing

The repository contains a unit test suite based on the Qt Test framework in
the `QuasarAppTests/` directory (structure and naming follow the
`HeartTests` suite of the `QuasarApp/Heart` repository): a single
`QuasarAppTest` executable with per-module test classes in
`QuasarAppTests/units/` (Params, Settings/ISettings, Locales,
GlobalUtils).

The tests are registered with the QuasarApp CMake layer
(`initTests()` + `addTests()`) and are enabled by the `QA_TESTS` CMake
option (default `ON`, disabled by default on Android and iOS). To build and
run the tests:

```sh
cmake -B build -G Ninja -DCMAKE_PREFIX_PATH=Your/Qt/Dir/Path
cmake --build build --parallel 8
cmake --build build --target test
```

The `test` target deploys the test executable with the CQtDeployer tool into
the (git-ignored) `Testing/` directory and runs it there, so the
[CQtDeployer](https://github.com/QuasarApp/CQtDeployer) tool must be
installed on the build machine.

## Include

#### The cmake build do not required Qt libraries. 
 
 * cd yourRepo
 * git submodule add https://github.com/QuasarApp/QuasarAppLib.git # add the repository of QtBigInt into your repo like submodule
 * git submodule update --init --recursive
 * Include in your CMakeLists.txt file the main CMakeLists.txt file of QuasarAppLib library
  >> add_subdirectory(QuasarAppLib)
 * Rebuild your project

```cmake
add_subdirectory(QuasarAppLib)
target_link_libraries(MyBinary PUBLIC QuasarApp)
```

### Note 

By Default QuasarAppLib makes as a static library. If you want to create a shared library just add the BUILD_SHARED_LIBS into your main CMakeLists.txt file.
Example :

```cmake
set(BUILD_SHARED_LIBS ON)
add_subdirectory(QuasarAppLib)
target_link_libraries(MyBinary PUBLIC QuasarApp)

```

# Usage

```cpp
#include <quasarapp.h>

if (!QuasarAppUtils::Params::parseParams(argc, argv)) {
    QuasarAppUtils::Params::log("Warning message", QuasarAppUtils::Warning);
    QuasarAppUtils::Params::showHelp();
    exit(0);
}
```

For more information, see the QuasarAppLib [documentation](https://quasarapp.github.io/QuasarAppLib/) and the [API reference](https://quasarapp.github.io/QuasarAppLib/api/).
