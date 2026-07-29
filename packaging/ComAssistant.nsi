!define APP_NAME "ComAssistant"
!define APP_VERSION "0.6.0"
!define SOURCE_DIR "..\dist\ComAssistant"

Name "${APP_NAME}"
OutFile "..\dist\ComAssistantSetup.exe"
InstallDir "$PROGRAMFILES64\${APP_NAME}"
RequestExecutionLevel admin

Page directory
Page instfiles
UninstPage uninstConfirm
UninstPage instfiles

Section "Install"
  SetOutPath "$INSTDIR"
  File /r "${SOURCE_DIR}\*"
  CreateShortcut "$DESKTOP\${APP_NAME}.lnk" "$INSTDIR\ComAssistant.exe"
  WriteUninstaller "$INSTDIR\Uninstall.exe"
SectionEnd

Section "Uninstall"
  Delete "$DESKTOP\${APP_NAME}.lnk"
  Delete "$INSTDIR\Uninstall.exe"
  RMDir /r "$INSTDIR"
SectionEnd

