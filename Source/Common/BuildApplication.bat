@ECHO OFF
REM Passes an application on to TightOS, which builds it. TightOS is where TIGHTOS_SYSTEM says, or else in the directory TightOS-System next to this one.
SETLOCAL
IF NOT DEFINED TIGHTOS_SYSTEM SET TIGHTOS_SYSTEM=%~dp0..\..\..\TightOS-System
IF NOT EXIST "%TIGHTOS_SYSTEM%\Source\Common\BuildApplication.bat" (
	ECHO TightOS is not in %TIGHTOS_SYSTEM%. Set TIGHTOS_SYSTEM to its directory.
	EXIT /B 1
)
CALL "%TIGHTOS_SYSTEM%\Source\Common\BuildApplication.bat" %*
