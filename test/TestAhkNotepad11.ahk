; =============================================================================
; Regression Tests Notepad11 Gui
; Needs files in a Test Directory:
; Notepad11.exe and Notepad11.ini (from distrib)
; Execute: AutoHotkey64.exe "TestAhkNotepad11.ahk"
; =============================================================================
#Requires AutoHotkey v2.0
SendMode("Input")
SetWorkingDir(A_ScriptDir)
CoordMode("Pixel", "Screen")
; =============================================================================

; All globals declared and initialised up front so functions always find them set.
global v_NP11Name      := "Notepad11"
global v_NP11TestDir   := A_WorkingDir . "\_TESTDIR"
global v_NP11IniFile   := v_NP11Name . ".ini"
global v_ExitCode     := 0
global v_Notepad11_PID := 0
global stdout         := ""

try {
    stdout := FileOpen("*", "w")
} catch OSError {
    ; stdout not available - script must be run from CMD with output redirection:
    ;   "%AHK_EXE%" /ErrorStdOut TestAhkNotepad11.ahk >> test.log 2>&1
    MsgBox("stdout not available.`nRun via: TestAhkNotepad11.cmd", "TestAhkNotepad11", "Iconx")
    ExitApp(1)
}

; =============================================================================

stdout.WriteLine("Run " . v_NP11Name . ": " . v_NP11TestDir . "\" . v_NP11Name . ".exe '" . v_NP11TestDir . "\" . v_NP11IniFile . ".")

try {
    Run(v_NP11TestDir . "\" . v_NP11Name . ".exe `"" . v_NP11TestDir . "\" . v_NP11IniFile . "`"", , , &v_Notepad11_PID)
} catch Error {
    v_Notepad11_PID := 0   ; Run() unsets &OutputVarPID on throw — restore it
    stdout.WriteLine("*** ERROR: " . v_NP11Name . " could not be launched.")
    v_ExitCode := 1
    Cleanup()
    ExitApp(v_ExitCode)
}
; -----------------------------------------------------------------------------

CHECK_NP11_STARTS()
Sleep(1000)
CHECK_WIN_TITLE()
Sleep(1000)
CHECK_ABOUT_BOX()
CHECK_LANGUAGE_MENU()

Cleanup()
ExitApp(0)
; =============================================================================

; =============================================================================
CHECK_NP11_STARTS() {
    global v_Notepad11_PID, v_NP11Name, stdout, v_ExitCode
    ; check that NP11 starts up
    if !WinWait("ahk_pid " . v_Notepad11_PID, , 10) {
        stdout.WriteLine("*** ERROR: " . v_NP11Name . "'s seems not to start in time ???")
        v_ExitCode := 2
        Cleanup()
        ExitApp(v_ExitCode)
    }
}
; =============================================================================

; =============================================================================
CHECK_WIN_TITLE() {
    global v_Notepad11_PID, v_NP11Name, v_NP11IniFile, v_NP11TestDir, stdout, v_ExitCode
    ; check Main Window Title
    local v_NP11Title := WinGetTitle("ahk_pid " . v_Notepad11_PID)
    stdout.WriteLine(v_NP11Name . "'s Title is: " . v_NP11Title)

    if !InStr(v_NP11Title, v_NP11Name) {
        v_ExitCode := 3
        stdout.WriteLine("*** ERROR: " . v_NP11Name . " missing in Title: ")
    }
    if !InStr(v_NP11Title, v_NP11IniFile) {
        v_ExitCode := 3
        stdout.WriteLine("*** ERROR: " . v_NP11IniFile . " missing in Title: ")
    }
    if !InStr(v_NP11Title, v_NP11TestDir) {
        v_ExitCode := 3
        stdout.WriteLine("*** ERROR: " . v_NP11TestDir . " missing in Title: ")
    }
    if (v_ExitCode != 0) {
        Cleanup()
        ExitApp(v_ExitCode)
    }
}
; =============================================================================

; =============================================================================
CHECK_ABOUT_BOX() {
    global v_Notepad11_PID, v_NP11Name, stdout, v_ExitCode
    ; check About DlgBox
    WinActivate("ahk_pid " . v_Notepad11_PID)

    ; Open Help -> About... via its keyboard shortcut (Shift+F1):
    Send("+{F1}")

    if !WinWait("About " . v_NP11Name, , 3) {
        stdout.WriteLine("*** ERROR: " . v_NP11Name . "'s About Box is not displayed!")
        v_ExitCode := 4
        Cleanup()
        ExitApp(v_ExitCode)
    }
    ; WM_COMMAND/IDOK: a synthesized ControlClick is unreliable on the CI runner's desktop
    PostMessage(0x0111, 1, 0, , "About " . v_NP11Name)
    if !WinWaitClose("About " . v_NP11Name, , 2) {
        stdout.WriteLine("*** ERROR: " . v_NP11Name . "'s About Box can not be closed!")
        v_ExitCode := 5
        Cleanup()
        ExitApp(v_ExitCode)
    }
}
; =============================================================================

; =============================================================================
CHECK_LANGUAGE_MENU() {
    global v_Notepad11_PID, v_NP11TestDir, stdout, v_ExitCode
    if !FileExist(v_NP11TestDir . "\lng\de-DE\np11lng.dll.mui") {
        stdout.WriteLine("Skipping lazy language menu check: no German language pack.")
        return
    }

    hwnd := WinExist("ahk_pid " . v_Notepad11_PID)
    menu := DllCall("GetMenu", "Ptr", hwnd, "Ptr")
    ; IDM_SET_TABSASSPACES starts the Settings popup before discovery.
    Loop DllCall("GetMenuItemCount", "Ptr", menu, "Int") {
        pos := A_Index - 1
        popup := DllCall("GetSubMenu", "Ptr", menu, "Int", pos, "Ptr")
        if (DllCall("GetMenuItemID", "Ptr", popup, "Int", 0, "UInt") != 42010)
            continue

        before := DllCall("GetMenuItemCount", "Ptr", popup, "Int")
        SendMessage(0x0117, popup, pos, , "ahk_id " . hwnd) ; WM_INITMENUPOPUP
        languages := DllCall("GetSubMenu", "Ptr", popup, "Int", 0, "Ptr")
        english := DllCall("GetMenuState", "Ptr", languages, "UInt", 34501, "UInt", 0, "Int")
        german := DllCall("GetMenuState", "Ptr", languages, "UInt", 34504, "UInt", 0, "Int")
        after := DllCall("GetMenuItemCount", "Ptr", popup, "Int")
        SendMessage(0x0117, popup, pos, , "ahk_id " . hwnd)
        if (english != -1 && (english & 8) && german != -1 && after = before + 3
            && DllCall("GetMenuItemCount", "Ptr", popup, "Int") = after)
            return
        break
    }

    stdout.WriteLine("*** ERROR: Settings did not populate the language menu once on first open.")
    v_ExitCode := 6
    Cleanup()
    ExitApp(v_ExitCode)
}
; =============================================================================

Cleanup() {
    global v_Notepad11_PID, v_NP11Name, stdout, v_ExitCode
    if (v_Notepad11_PID > 0) {
        WinClose("ahk_pid " . v_Notepad11_PID, , 2)
        if WinExist("ahk_pid " . v_Notepad11_PID)
            WinWaitClose("ahk_pid " . v_Notepad11_PID, , 10)
    }
    if (v_ExitCode != 0)
        stdout.WriteLine("*** ERROR: Testing " . v_NP11Name . " exit with: " . v_ExitCode)
    else
        stdout.WriteLine("Testing " . v_NP11Name . ": All tests PASSED.")
}
; =============================================================================
