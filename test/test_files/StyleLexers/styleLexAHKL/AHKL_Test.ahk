; =============================================================================
; Regression Tests Notepad11 Gui
; Needs files in a Test Directory:
; Notepad11.exe and Notepad11.ini (from distrib)
; Execute: AutoHotkeyU32.exe "TestAhkNotepad11.ahk"
; =============================================================================
#NoEnv  ; Recommended for performance and compatibility with future AutoHotkey releases.
; #Warn  ; Enable warnings to assist with detecting common errors.
SendMode Input  ; Recommended for new scripts due to its superior speed and reliability.
SetWorkingDir %A_ScriptDir%  ; Ensures a consistent starting directory.
SetBatchLines, -1
StringCaseSense, Off
CoordMode, Pixel, Screen
; =============================================================================

v_NP11Name = Notepad11
v_NP11TestDir = %A_WorkingDir%\_TESTDIR
v_NP11IniFile = %v_NP11Name%.ini

stdout := FileOpen("*", "w")
v_ExitCode := 0

; =============================================================================

Run, %v_NP11TestDir%/%v_NP11Name%.exe %v_NP11TestDir%/%v_NP11IniFile%, , UseErrorLevel, v_Notepad11_PID
v_ErrLevel = %ErrorLevel%
if (v_ErrLevel != 0)
{
    stdout.WriteLine("*** ERROR: " . v_NP11Name . "could not be launched.")
    v_ExitCode := 1
    Goto LABEL_END
}
; -----------------------------------------------------------------------------

GoSub CHECK_NP11_STARTS
Sleep, 500
GoSub CHECK_WIN_TITLE
Sleep, 500
GoSub CHECK_ABOUT_BOX


Goto LABEL_END
; =============================================================================

; =============================================================================
CHECK_NP11_STARTS:
; check that NP11 starts up
WinWait ahk_pid %v_Notepad11_PID%, , 10
v_ErrLevel = %ErrorLevel%
if (v_ErrLevel != 0)
{
    stdout.WriteLine("*** ERROR: " . v_NP11Name . "'s seems not to start in time ???")
    v_ExitCode := 2
    Goto LABEL_END
}
Return
; =============================================================================

; =============================================================================
CHECK_WIN_TITLE:
; check Main Window Title
WinGetTitle, v_NP11Title, ahk_pid %v_Notepad11_PID%

IfNotInString, v_NP11Title, %v_NP11Name%
{
    v_ExitCode := 3
    stdout.WriteLine("*** ERROR: " . v_NP11Name . " missing in Title: " . v_NP11Title)
}
IfNotInString, v_NP11Title, %v_NP11IniFile%
{
    v_ExitCode := 3
    stdout.WriteLine("*** ERROR: " . v_NP11IniFile . " missing in Title: " . v_NP11Title)
}
IfNotInString, v_NP11Title, %v_NP11TestDir%
{
    v_ExitCode := 3
    stdout.WriteLine("*** ERROR: " . v_NP11TestDir . " missing in Title: " . v_NP11Title)
}
If (v_ExitCode != 0)
{
    Goto LABEL_END
}
Return
; =============================================================================

; =============================================================================
CHECK_ABOUT_BOX:
; check About DlgBox
WinActivate, ahk_pid %v_Notepad11_PID%

; This will select File->Open in Notepad:
WinMenuSelectItem, ahk_pid %v_Notepad11_PID%, , Help, About...

WinWait, About %v_NP11Name%, , 3
v_ErrLevel = %ErrorLevel%
if (v_ErrLevel != 0)
{
    v_ExitCode := 4
    stdout.WriteLine("*** ERROR: " . v_NP11Name . "'s About Box is not displayed!")
    Goto LABEL_END
}
WinActivate  ; About Box
;ControlFocus, OK, About %v_NP11Name%
 ControlClick, OK, About %v_NP11Name%
;Send {Enter}
WinWaitClose, About %v_NP11Name%, , 2
v_ErrLevel = %ErrorLevel%
if (v_ErrLevel != 0)
{
    v_ExitCode := 5
    stdout.WriteLine("*** ERROR: " . v_NP11Name . "'s About Box can not be closed!")
    Goto LABEL_END
}
Return
; =============================================================================
 
; =============================================================================
LABEL_END:
WinClose ahk_pid %v_Notepad11_PID%, , 2
v_ErrLevel = %ErrorLevel%
if (v_ErrLevel != 0)
{
    v_ExitCode := 99
    stdout.WriteLine("*** ERROR: " . v_NP11Name . "can not be closed!")
}
; -------------------------------------
WinWaitClose ahk_pid %v_Notepad11_PID%
v_ErrLevel = %ErrorLevel%
if (v_ErrLevel != 0)
{
    v_ExitCode := 111
    ; FORCED Kill / HANGUP
}
; -------------------------------------
if (v_ExitCode != 0)
{
  stdout.WriteLine("*** ERROR: Testing " . v_NP11Name . " exit with: " . v_ExitCode)
  ExitApp, %v_ExitCode%
}
stdout.WriteLine("Testing " . v_NP11Name . ": All tests PASSED.")
ExitApp, 0
; =============================================================================
