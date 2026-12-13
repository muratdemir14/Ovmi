@echo off
setlocal
cmake -S . -B build -DOVMI_BUILD_TESTS=ON
if errorlevel 1 exit /b %errorlevel%
cmake --build build --config Release --parallel 2
if errorlevel 1 exit /b %errorlevel%
ctest --test-dir build -C Release --output-on-failure
exit /b %errorlevel%
