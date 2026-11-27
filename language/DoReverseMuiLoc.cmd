@echo off
setlocal

rem for DLL generation: Project-Config: Linker: Manifest: Generate: NO  (/MANIFEST:NO)

rem en-US 
mkdir "$(TargetDir)..\en-US"
::"$(UCRTContentRoot)bin\$(WindowsTargetPlatformVersion)\x86\muirct.exe" -q "$(SolutionDir)language\DoReverseMuiLoc.rcconfig" -v 2 -x $(LangID) -g 0x0409 "$(TargetDir)$(TargetFileName)" "$(TargetDir)..\np11lng.dll" "$(TargetDir)..\en-US\np11lng.dll.mui"

rem de-DE, fr-FR, es-ES, af-AF
mkdir "$(TargetDir)..\de-DE"
"$(UCRTContentRoot)bin\$(WindowsTargetPlatformVersion)\x86\muirct.exe" -q "$(SolutionDir)language\DoReverseMuiLoc.rcconfig" -v 2 -x $(LangID) -g 0x0409 "$(TargetDir)$(TargetFileName)" "$(TargetDir)$(TargetFileName).discard" "$(TargetDir)..\de-DE\np11lng.dll.mui"

::~~~for %%F in ($(TargetDir)*.dll.mui) do "$(UCRTContentRoot)bin\$(WindowsTargetPlatformVersion)\x86\muirct.exe" -c "$(TargetDir)np11lng.dll" -e "%%F"

"$(UCRTContentRoot)bin\$(WindowsTargetPlatformVersion)\x86\muirct.exe" -c "$(TargetDir)np11lng.dll" -e "$(TargetDir)de-DE\np11lng.dll.mui"
"$(UCRTContentRoot)bin\$(WindowsTargetPlatformVersion)\x86\muirct.exe" -c "$(TargetDir)np11lng.dll" -e "$(TargetDir)fr-FR\np11lng.dll.mui"
"$(UCRTContentRoot)bin\$(WindowsTargetPlatformVersion)\x86\muirct.exe" -c "$(TargetDir)np11lng.dll" -e "$(TargetDir)es-ES\np11lng.dll.mui"
"$(UCRTContentRoot)bin\$(WindowsTargetPlatformVersion)\x86\muirct.exe" -c "$(TargetDir)np11lng.dll" -e "$(TargetDir)af-AF\np11lng.dll.mui"


:: --- OLD  BATCH  ---

set MUIRCT_EXE=C:\Program Files (x86)\Windows Kits\10\bin\10.0.17134.0\x86\muirct.exe
set COMPDIR=.\Bin\Debug_x64_v141

mkdir "%COMPDIR%\en-US"
"%MUIRCT_EXE%" -q DoReverseMuiLoc.rcconfig -v 2 -x 0x0409 -g 0x0409 "%COMPDIR%\lng\np11_en_us.dll" "%COMPDIR%\np11lng.dll" "%COMPDIR%\en-US\np11lng.dll.mui"
"%MUIRCT_EXE%" -c "%COMPDIR%\np11lng.dll" -e "%COMPDIR%\en-US\np11lng.dll.mui"

mkdir "%COMPDIR%\de-DE"
"%MUIRCT_EXE%" -q DoReverseMuiLoc.rcconfig -v 2 -x 0x0407 -g 0x0409 "%COMPDIR%\lng\np11_de_de.dll" "%COMPDIR%\lng\np11lng_de_discard.dll" "%COMPDIR%\de-DE\np11lng.dll.mui"
"%MUIRCT_EXE%" -c "%COMPDIR%\np11lng.dll" -e "%COMPDIR%\de-DE\np11lng.dll.mui"

mkdir "%COMPDIR%\es-ES"
"%MUIRCT_EXE%" -q DoReverseMuiLoc.rcconfig -v 2 -x 0x0C0A -g 0x0409 "%COMPDIR%\lng\np11_es_es.dll" "%COMPDIR%\lng\np11lng_es_discard.dll" "%COMPDIR%\es-ES\np11lng.dll.mui"
"%MUIRCT_EXE%" -c "%COMPDIR%\np11lng.dll" -e "%COMPDIR%\es-ES\np11lng.dll.mui"

mkdir "%COMPDIR%\fr-FR"
"%MUIRCT_EXE%" -q DoReverseMuiLoc.rcconfig -v 2 -x 0x040C -g 0x0409 "%COMPDIR%\lng\np11_fr_fr.dll" "%COMPDIR%\lng\np11lng_fr_discard.dll" "%COMPDIR%\fr-FR\np11lng.dll.mui"
"%MUIRCT_EXE%" -c "%COMPDIR%\np11lng.dll" -e "%COMPDIR%\fr-FR\np11lng.dll.mui"

endlocal
pause

