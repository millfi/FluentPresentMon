:: Copyright (C) 2017-2024 Intel Corporation
:: SPDX-License-Identifier: MIT
@echo off
setlocal
set src=Tools\generate\readme
set dst=README-ConsoleApplication.md

pushd "%~dp0..\..\.."

type %src%\ConsoleIntro.md>%dst%

echo.>>%dst%
echo ## Command line options>>%dst%

Tools\awk.exe -f %src%\args.awk PresentMon\CommandLine.cpp>>%dst%

echo.>>%dst%
type %src%\CSVIntro.md>>%dst%

echo.>>%dst%
Tools\awk.exe -f %src%\metrics.awk IntelPresentMon\metrics.csv>>%dst%

type %src%\CSVOutro.md>>%dst%

popd
exit /b 0
