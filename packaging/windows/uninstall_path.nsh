; Included at the start of the uninstall section of the CPack NSIS script
; (CPACK_NSIS_EXTRA_UNINSTALL_COMMANDS in the top-level CMakeLists.txt). Removes
; the PATH entry that install_path.nsh added. CPack's own code to do that runs
; later and then finds nothing to remove.

!include LogicLib.nsh

ReadRegStr $1 SHCTX "${CNH_UNINSTALL_KEY}" "PathEntryKey"
${If} $1 != ""
  InitPluginsDir
  File "/oname=$PLUGINSDIR\edit_path.ps1" "${__FILEDIR__}\edit_path.ps1"
  nsExec::ExecToLog '"$SYSDIR\WindowsPowerShell\v1.0\powershell.exe" -NoProfile -NonInteractive -InputFormat None -ExecutionPolicy Bypass -File "$PLUGINSDIR\edit_path.ps1" remove "$1" "$INSTDIR\bin"'
  Pop $0
  ${If} $0 == "0"
    SendMessage ${HWND_BROADCAST} ${WM_WININICHANGE} 0 "STR:Environment" /TIMEOUT=5000
  ${ElseIf} $0 != "2"
    MessageBox MB_OK|MB_ICONEXCLAMATION "This folder could not be removed from PATH. Remove it yourself:$\r$\n$INSTDIR\bin" /SD IDOK
  ${EndIf}
${EndIf}
