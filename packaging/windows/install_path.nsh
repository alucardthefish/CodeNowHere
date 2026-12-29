; Included in the install section of the CPack NSIS script, after the files are
; installed (CPACK_NSIS_EXTRA_INSTALL_COMMANDS in the top-level CMakeLists.txt).
;
; CPACK_NSIS_MODIFY_PATH shows the page that asks about PATH. The code CPack has
; to act on the answer is not used: it cannot handle a PATH of more than 1024
; characters, and it never adds anything in a silent install.

!include LogicLib.nsh

; The v3.0.0 installer set CNH_TEMPLATES. Remove it when installing over that
; version; any other value was set by the user.
ReadRegStr $0 HKCU "Environment" "CNH_TEMPLATES"
${If} $0 == "$INSTDIR\share\cnh\cnh_templates"
  DeleteRegValue HKCU "Environment" "CNH_TEMPLATES"
${EndIf}

; A silent install (/S) has no page to ask on: it adds cnh for all users.
StrCpy $1 ""
${If} ${Silent}
${OrIf} $ADD_TO_PATH_ALL_USERS == "1"
  StrCpy $1 "HKLM\SYSTEM\CurrentControlSet\Control\Session Manager\Environment"
${ElseIf} $ADD_TO_PATH_CURRENT_USER == "1"
  StrCpy $1 "HKCU\Environment"
${EndIf}

${If} $1 != ""
  InitPluginsDir
  File "/oname=$PLUGINSDIR\edit_path.ps1" "${__FILEDIR__}\edit_path.ps1"
  nsExec::ExecToLog '"$SYSDIR\WindowsPowerShell\v1.0\powershell.exe" -NoProfile -NonInteractive -InputFormat None -ExecutionPolicy Bypass -File "$PLUGINSDIR\edit_path.ps1" add "$1" "$INSTDIR\bin"'
  Pop $0
  ${If} $0 == "0"
    ; For the uninstaller, which removes only an entry added here.
    WriteRegStr SHCTX "${CNH_UNINSTALL_KEY}" "PathEntryKey" "$1"
    ; New terminals see the change without logging off.
    SendMessage ${HWND_BROADCAST} ${WM_WININICHANGE} 0 "STR:Environment" /TIMEOUT=5000
  ${ElseIf} $0 != "2"
    MessageBox MB_OK|MB_ICONEXCLAMATION "cnh is installed, but it could not be added to PATH. Add this folder yourself:$\r$\n$INSTDIR\bin" /SD IDOK
  ${EndIf}
${EndIf}

; Skip CPack's own PATH code, which runs next.
StrCpy $DO_NOT_ADD_TO_PATH "1"
