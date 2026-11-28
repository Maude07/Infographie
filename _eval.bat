@echo off
"C:\Program Files\Microsoft Visual Studio\2022\Community\MSBuild\Current\Bin\MSBuild.exe" "%~dp0TP_Infographie.vcxproj" /t:GetTargetPath /p:Configuration=Debug /p:Platform=x64 /nologo /v:n
echo EXITCODE %ERRORLEVEL%
