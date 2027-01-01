@ECHO OFF
REM Builds DiskTree and its setup, Setup\Output\DiskTree-Setup.bxe. TightOS is where TIGHTOS_SYSTEM says, or else in the directory
REM TightOS-System next to this one: build that first.
REM   Build.bat          Compiles only what has changed.
REM   Build.bat debug    The Debug build instead of Release. It goes to Obj\Debug\FileSystem.
REM   Build.bat clean    Compiles everything in here again. Also after debug: Build.bat debug clean
SETLOCAL
IF NOT DEFINED TIGHTOS_SYSTEM SET TIGHTOS_SYSTEM=%~dp0..\TightOS-System
IF NOT EXIST "%TIGHTOS_SYSTEM%\Source\Common\BuildRepositories.bat" (
	ECHO TightOS is not in %TIGHTOS_SYSTEM%. Set TIGHTOS_SYSTEM to its directory.
	EXIT /B 1
)
CALL "%TIGHTOS_SYSTEM%\Source\Common\BuildRepositories.bat" %* "%~dp0."
EXIT /B %ERRORLEVEL%
