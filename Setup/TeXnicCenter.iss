;TeXnicCenter Inno Setup Script
;Requires Inno Setup 7.0 or newer.

;-------------------------------------------
; Some defines
;-------------------------------------------

;Uncomment this for an Alpha Build
#define ALPHA_BUILD

;For debugging the Inno preprocessor and logging
;#define Debug

;Code signing: not implemented, but prepared:
;compile with "ISCC /DCODESIGN TeXnicCenter.iss" and define a Sign Tool named "txcsign",
;either in the IDE (Tools > Configure Sign Tools) or on the command line, e.g. for Azure Artifact Signing:
;  ISCC /DCODESIGN "/Stxcsign=signtool.exe sign /v /fd SHA256 /tr http://timestamp.acs.microsoft.com /td SHA256 /dlib <path>\Azure.CodeSigning.Dlib.dll /dmdf <path>\metadata.json $f" TeXnicCenter.iss
;Setup.exe, the uninstaller and the TeXnicCenter binaries are signed then.
;#define CODESIGN

;Minimum version of the Microsoft Visual C++ Runtime (v14).
;This must be at least the version of the MSVC toolset used for the release build
;(see "VC\Redist\MSVC" in the Visual Studio installation).
#define VCREDIST_MIN_MAJOR 14
#define VCREDIST_MIN_MINOR 52
#define VCREDIST_URL       "https://aka.ms/vc14/vc_redist.x64.exe"

;Additional software that the setup can download and install.
;MiKTeX: this link always redirects to the latest Basic MiKTeX installer on a CTAN mirror.
#define MIKTEX_URL         "https://miktex.org/download/win/basic-miktex-x64.exe"
#define MIKTEX_PAGE        "https://miktex.org/download"
;TeX Live: this link always redirects to the latest network installer on a CTAN mirror.
#define TEXLIVE_URL        "https://mirror.ctan.org/systems/texlive/tlnet/install-tl-windows.exe"
#define TEXLIVE_PAGE       "https://tug.org/texlive/windows.html"
;SumatraPDF has no such link. We read the link to the latest 64-bit installer from its download page.
;If that fails, e.g. because the page has changed, we use the fixed link below.
;TODO: Update it now and then.
#define SUMATRA_PAGE       "https://www.sumatrapdfreader.org/download-free-pdf-viewer"
#define SUMATRA_SITE       "https://www.sumatrapdfreader.org"
#define SUMATRA_URL        "https://www.sumatrapdfreader.org/dl/rel/3.6.1/SumatraPDF-3.6.1-64-install.exe"

;-------------------------------------------
; TODO
;-------------------------------------------

;~ The wizard images are still the classic 164x314 and 55x58 bitmaps. The modern wizard style scales them up.
;~ Provide larger PNG versions for a sharp look on high-DPI screens (several sizes can be given, separated by commas).

;-------------------------------------------
; Start of the actual script
;-------------------------------------------

;We only ship a 64-bit version.
#define BIN_DIR           "..\Output\Product\x64\Release"

#define APP_NAME          GetStringFileInfo(BIN_DIR + "\TeXnicCenter.exe", PRODUCT_NAME)
#define APP_VERSION       GetStringFileInfo(BIN_DIR + "\TeXnicCenter.exe", PRODUCT_VERSION)
#define APP_PUBLISHER     GetStringFileInfo(BIN_DIR + "\TeXnicCenter.exe", COMPANY_NAME)
#define APP_COPYRIGHT     GetStringFileInfo(BIN_DIR + "\TeXnicCenter.exe", LEGAL_COPYRIGHT)
#define REGNAME           "TeXnicCenter"
;Until 2026, TeXnicCenter used these names. Settings stored under the old name are copied by TeXnicCenter, not moved,
;since an older version may still be installed.
#define OLD_REGNAME       "TeXnicCenterNT"
#define OLD_PROGID_PREFIX "TeXnicCenter2.AssocFile."

;Name under which TeXnicCenter is known to Windows' "Default apps"
#define REGISTERED_APP    "TeXnicCenter"
#define CAPABILITIES_KEY  "Software\ToolsCenter\" + REGNAME + "\Capabilities"
#define PROGID_PREFIX     "TeXnicCenter.AssocFile."

;Alpha Builds can be used side-by-side with stable builds.
;Hence, they go by default into other directories.
#ifdef ALPHA_BUILD
  #define APP_ID            APP_NAME + " Alpha"
#else
  #define APP_ID            APP_NAME
#endif

;~ We need that for the file name of the setup itself
#define APP_VERSION_NOSPACE StringChange(APP_VERSION, " ", "")

#ifdef CODESIGN
  #define SIGNFLAG "signonce"
#else
  #define SIGNFLAG ""
#endif

[Setup]
;Output
OutputDir=..\Output\Setup
OutputBaseFilename=TXCSetup_{#APP_VERSION_NOSPACE}_x64
;About TeXnicCenter
AppName={#APP_NAME}
AppVersion={#APP_VERSION}
AppVerName={#APP_NAME} Version {#APP_VERSION}
AppID={#APP_ID}
AppPublisher={#APP_PUBLISHER}
AppPublisherURL=https://www.texniccenter.org/
AppSupportURL=https://www.texniccenter.org/docs
AppUpdatesURL=https://www.texniccenter.org/download
AppCopyright={#APP_COPYRIGHT}
LicenseFile=GPL.rtf
DefaultDirName={autopf}\{#APP_ID}
DefaultGroupName={#APP_ID}
;Previous
UsePreviousAppDir=yes
;Install for all users (default) or only for the current user. The user chooses in a dialog at the start,
;or with /ALLUSERS or /CURRENTUSER on the command line. Updates keep the mode of the previous installation.
PrivilegesRequired=admin
PrivilegesRequiredOverridesAllowed=dialog commandline
;Requirements: Windows 10 or newer, 64-bit (x64 or Windows 11 on Arm, which emulates x64)
MinVersion=10.0
ArchitecturesAllowed=x64compatible
ArchitecturesInstallIn64BitMode=x64compatible
;Setup
AllowNoIcons=yes
AlwaysShowDirOnReadyPage=yes
AlwaysShowGroupOnReadyPage=yes
AlwaysShowComponentsList=yes
;Show the language dialog only if none of our languages matches the Windows UI language
ShowLanguageDialog=auto
UninstallDisplayIcon={app}\TeXnicCenter.exe
SetupIconFile=..\TeXnicCenter\res\TeXnicCenter.ico
;Modern look, following the light/dark mode of Windows
WizardStyle=modern dynamic
WizardImageFile=TXCWizardImage.bmp
WizardSmallImageFile=TXCWizardSmallImage.bmp
ChangesAssociations=yes
;Close a running TeXnicCenter before files are replaced
CloseApplications=yes
RestartApplications=no
;We write to user areas (desktop icon, 'Send To', resetting the workspace) on purpose.
;In an all-users installation, these concern the user who runs the setup.
UsedUserAreasWarning=no
;Compression
SolidCompression=yes
InternalCompressLevel=ultra64
Compression=lzma2/ultra64
#ifdef CODESIGN
SignTool=txcsign
SignToolRetryCount=3
#endif
#ifdef Debug
SetupLogging=yes
UninstallLogging=yes
#endif

[Languages]
Name: english; MessagesFile: compiler:Default.isl
;Languages with official translations from Inno Setup
Name: bulgarian; MessagesFile: compiler:Languages\Bulgarian.isl
Name: catalan; MessagesFile: compiler:Languages\Catalan.isl
Name: corsican; MessagesFile: compiler:Languages\Corsican.isl
Name: czech; MessagesFile: compiler:Languages\Czech.isl
Name: danish; MessagesFile: compiler:Languages\Danish.isl
Name: dutch; MessagesFile: compiler:Languages\Dutch.isl
Name: finnish; MessagesFile: compiler:Languages\Finnish.isl
Name: french; MessagesFile: compiler:Languages\French.isl
Name: german; MessagesFile: compiler:Languages\German.isl
Name: hungarian; MessagesFile: compiler:Languages\Hungarian.isl
Name: icelandic; MessagesFile: compiler:Languages\Icelandic.isl
Name: italian; MessagesFile: compiler:Languages\Italian.isl
Name: lithuanian; MessagesFile: compiler:Languages\Lithuanian.isl
Name: norwegian; MessagesFile: compiler:Languages\Norwegian.isl
Name: polish; MessagesFile: compiler:Languages\Polish.isl
Name: portuguese; MessagesFile: compiler:Languages\Portuguese.isl
Name: brazilianportuguese; MessagesFile: compiler:Languages\BrazilianPortuguese.isl
Name: russian; MessagesFile: compiler:Languages\Russian.isl
Name: slovak; MessagesFile: compiler:Languages\Slovak.isl
Name: slovenian; MessagesFile: compiler:Languages\Slovenian.isl
Name: spanish; MessagesFile: compiler:Languages\Spanish.isl
Name: swedish; MessagesFile: compiler:Languages\Swedish.isl
Name: turkish; MessagesFile: compiler:Languages\Turkish.isl
Name: ukrainian; MessagesFile: compiler:Languages\Ukrainian.isl
Name: chinesesimplified; MessagesFile: compiler:Languages\ChineseSimplified.isl
Name: japanese; MessagesFile: compiler:Languages\Japanese.isl
Name: arabic; MessagesFile: compiler:Languages\Arabic.isl

[CustomMessages]
;Texts without a language prefix are used for all languages that do not have their own translation below.
CompAppFiles=Application Files (TeXnicCenter core components)
CompHelpFiles=Help Files (Help for TeXnicCenter and LaTeX reference)
CompTemplates=LaTeX Templates
CompDictionaries=Dictionaries
TypeTypical=Typical (Recommended)
TypeCompact=Compact (Requires less space)
TypeCustom=Custom (Lets you choose, which components to install)
GroupLinks=Links and Associations
GroupCustomizations=Settings of previously installed versions of TeXnicCenter
TaskDesktopLink=Create a desktop icon
TaskSendToLink=Add TeXnicCenter to the 'Send To' menu
TaskFileAssociations=Make TeXnicCenter the default editor for LaTeX and BibTeX files
TaskResetWorkspace=Keep previous settings except for UI customizations (menus, toolbars, shortcuts) [recommended]
HelpIconName=TeXnicCenter Help
LaunchTXC=Launch TeXnicCenter
OpenDefaultApps=Open the Windows settings for default apps to check the file associations of TeXnicCenter
DownloadingVCRedist=Downloading the Microsoft Visual C++ Runtime...
InstallingVCRedist=Installing the Microsoft Visual C++ Runtime...
VCRedistFailed=The Microsoft Visual C++ Runtime could not be installed (error code %1).%n%nTeXnicCenter needs this runtime. Please install it from%n%n%2
UninstallUserSettings=Do you also want to remove your personal TeXnicCenter settings (options, output profiles, menus, toolbars and shortcuts)?%n%nYour documents and your personal dictionary are not affected.
LaTeXProjectTypeName=TeXnicCenter Project
GroupExtraSoftware=Additional software (downloaded from the Internet)
TaskInstallMiKTeX=Install MiKTeX, a LaTeX distribution (download of about 150 MB)
TaskInstallTeXLive=Install TeX Live, a LaTeX distribution (download of about 20 MB; its setup then downloads the packages you choose, up to several GB)
TaskInstallSumatra=Install SumatraPDF, a PDF viewer with forward and inverse search (download of about 11 MB)
DownloadingExtras=Downloading additional software
DownloadingExtrasDesc=Please wait while Setup downloads the additional software you selected.
DownloadFailed=%1 could not be downloaded:%n%n%2%n%nDo you want to continue without %1? You can install it later yourself from%n%n%3
InstallingMiKTeX=Waiting for the MiKTeX setup to finish...
InstallingTeXLive=Waiting for the TeX Live setup to finish...
InstallingSumatra=Waiting for the SumatraPDF setup to finish...
ExtraInstallFailed=The setup of %1 could not be started (error code %2).%n%nYou can install it yourself from%n%n%3

german.CompAppFiles=Programmdateien (TeXnicCenter-Kernkomponenten)
german.CompHelpFiles=Hilfedateien (Hilfe zu TeXnicCenter und LaTeX-Referenz)
german.CompTemplates=LaTeX-Vorlagen
german.CompDictionaries=Wörterbücher
german.TypeTypical=Typisch (empfohlen)
german.TypeCompact=Minimal (benötigt weniger Platz)
german.TypeCustom=Benutzerdefiniert (Sie wählen die zu installierenden Komponenten)
german.GroupLinks=Verknüpfungen und Dateizuordnungen
german.GroupCustomizations=Einstellungen früher installierter Versionen von TeXnicCenter
german.TaskDesktopLink=Desktop-Symbol erstellen
german.TaskSendToLink=TeXnicCenter zum Menü „Senden an“ hinzufügen
german.TaskFileAssociations=TeXnicCenter als Standardeditor für LaTeX- und BibTeX-Dateien verwenden
german.TaskResetWorkspace=Bisherige Einstellungen übernehmen, außer Anpassungen der Oberfläche (Menüs, Symbolleisten, Tastenkürzel) [empfohlen]
german.HelpIconName=TeXnicCenter-Hilfe
german.LaunchTXC=TeXnicCenter starten
german.OpenDefaultApps=Die Windows-Einstellungen für Standard-Apps öffnen, um die Dateizuordnungen von TeXnicCenter zu prüfen
german.DownloadingVCRedist=Die Microsoft Visual C++ Runtime wird heruntergeladen...
german.InstallingVCRedist=Die Microsoft Visual C++ Runtime wird installiert...
german.VCRedistFailed=Die Microsoft Visual C++ Runtime konnte nicht installiert werden (Fehlercode %1).%n%nTeXnicCenter benötigt diese Laufzeitumgebung. Bitte installieren Sie sie von%n%n%2
german.UninstallUserSettings=Möchten Sie auch Ihre persönlichen Einstellungen von TeXnicCenter entfernen (Optionen, Ausgabeprofile, Menüs, Symbolleisten und Tastenkürzel)?%n%nIhre Dokumente und Ihr persönliches Wörterbuch bleiben erhalten.
german.LaTeXProjectTypeName=TeXnicCenter-Projekt
german.GroupExtraSoftware=Zusätzliche Software (wird aus dem Internet heruntergeladen)
german.TaskInstallMiKTeX=MiKTeX installieren, eine LaTeX-Distribution (Download von etwa 150 MB)
german.TaskInstallTeXLive=TeX Live installieren, eine LaTeX-Distribution (Download von etwa 20 MB; dessen Setup lädt dann die gewählten Pakete herunter, bis zu mehreren GB)
german.TaskInstallSumatra=SumatraPDF installieren, einen PDF-Betrachter mit Vorwärts- und Rückwärtssuche (Download von etwa 11 MB)
german.DownloadingExtras=Zusätzliche Software wird heruntergeladen
german.DownloadingExtrasDesc=Bitte warten Sie, während Setup die ausgewählte zusätzliche Software herunterlädt.
german.DownloadFailed=%1 konnte nicht heruntergeladen werden:%n%n%2%n%nMöchten Sie ohne %1 fortfahren? Sie können es später selbst installieren von%n%n%3
german.InstallingMiKTeX=Warten, bis das Setup von MiKTeX beendet ist...
german.InstallingTeXLive=Warten, bis das Setup von TeX Live beendet ist...
german.InstallingSumatra=Warten, bis das Setup von SumatraPDF beendet ist...
german.ExtraInstallFailed=Das Setup von %1 konnte nicht gestartet werden (Fehlercode %2).%n%nSie können es selbst installieren von%n%n%3

[Types]
Name: typical; Description: {cm:TypeTypical}
Name: compact; Description: {cm:TypeCompact}
Name: custom; Description: {cm:TypeCustom}; Flags: iscustom

[Components]
Name: Application_Files; Description: {cm:CompAppFiles}; Flags: fixed; Types: compact typical custom
Name: Help_Files; Description: {cm:CompHelpFiles}; Types: typical custom
Name: Templates; Description: {cm:CompTemplates}; Types: custom typical
Name: Templates\English; Description: English LaTeX Templates; Types: custom typical
Name: Templates\Deutsch; Description: Deutsche LaTeX Vorlagen; Types: custom typical
Name: Templates\Preview; Description: Preview Templates; Types: custom typical
Name: Dictionaries; Description: {cm:CompDictionaries}; Types: custom typical
Name: Dictionaries\English; Description: English (US & GB); Types: custom typical
Name: Dictionaries\Deutsch; Description: Deutsch; Types: custom typical
Name: Dictionaries\Francais; Description: Français (Moderne, Classique, Réforme 1990, Toutes variantes); Types: custom
Name: Dictionaries\Espanol; Description: Español; Types: custom
Name: Dictionaries\Italiano; Description: Italiano; Types: custom
Name: Dictionaries\Nederlands; Description: Nederlands; Types: custom
Name: Dictionaries\Polski; Description: Polski; Types: custom
Name: Dictionaries\Portugues; Description: Português (PT & BR); Types: custom
Name: Dictionaries\Russkij; Description: Русский; Types: custom
Name: Dictionaries\Svenska; Description: Svenska (SV & FI); Types: custom
Name: Dictionaries\Ukrainska; Description: Українська; Types: custom

[Tasks]
Name: DesktopLink; Description: {cm:TaskDesktopLink}; GroupDescription: {cm:GroupLinks}
Name: SendToLink; Description: {cm:TaskSendToLink}; GroupDescription: {cm:GroupLinks}; Flags: unchecked
Name: FileAssociations; Description: {cm:TaskFileAssociations}; GroupDescription: {cm:GroupLinks}
Name: ResetWorkspace; Description: {cm:TaskResetWorkspace}; GroupDescription: {cm:GroupCustomizations}
;Offered only if not installed yet, and off by default. The [Code] section downloads them and starts their installers.
;MiKTeX and TeX Live are offered as long as no LaTeX distribution is found. The user may choose both.
Name: InstallMiKTeX; Description: {cm:TaskInstallMiKTeX}; GroupDescription: {cm:GroupExtraSoftware}; Flags: unchecked; Check: not IsTeXInstalled
Name: InstallTeXLive; Description: {cm:TaskInstallTeXLive}; GroupDescription: {cm:GroupExtraSoftware}; Flags: unchecked; Check: not IsTeXInstalled
Name: InstallSumatra; Description: {cm:TaskInstallSumatra}; GroupDescription: {cm:GroupExtraSoftware}; Flags: unchecked; Check: not IsSumatraInstalled

[Files]
;Microsoft Visual C++ Runtime: downloaded from Microsoft and installed only if missing or too old.
Source: {#VCREDIST_URL}; DestName: vc_redist.x64.exe; DestDir: {tmp}; ExternalSize: 19_000_000; Flags: external download ignoreversion; Check: VCRedistNeedsInstall; BeforeInstall: SetStatus('DownloadingVCRedist'); AfterInstall: InstallVCRedist

;Application Files
Source: {#BIN_DIR}\TeXnicCenter.exe; DestDir: {app}; Components: Application_Files; Flags: ignoreversion {#SIGNFLAG}
Source: {#BIN_DIR}\Shared.dll; DestDir: {app}; Components: Application_Files; Flags: ignoreversion {#SIGNFLAG}
Source: {#BIN_DIR}\Language\*.dll; DestDir: {app}\Language; Components: Application_Files; Flags: ignoreversion {#SIGNFLAG}

;Some other files
Source: {#BIN_DIR}\GPL_english.htm; DestDir: {app}; Components: Application_Files; Flags: ignoreversion
Source: {#BIN_DIR}\GPL_german.htm; DestDir: {app}; Components: Application_Files; Flags: ignoreversion
Source: {#BIN_DIR}\Tips_english.txt; DestDir: {app}; Components: Application_Files; Flags: ignoreversion
Source: {#BIN_DIR}\Tips_german.txt; DestDir: {app}; Components: Application_Files; Flags: ignoreversion
Source: {#BIN_DIR}\UserImages.bmp; DestDir: {app}; Components: Application_Files; Flags: promptifolder comparetimestamp

;Packages and other XML files
Source: {#BIN_DIR}\*.xsd; DestDir: {app}; Components: Application_Files; Flags: promptifolder comparetimestamp
Source: {#BIN_DIR}\Packages\*.xml; DestDir: {app}\Packages; Components: Application_Files; Flags: promptifolder comparetimestamp
Source: {#BIN_DIR}\Packages\*.bmp; DestDir: {app}\Packages; Components: Application_Files; Flags: promptifolder comparetimestamp

;Help
Source: {#BIN_DIR}\Help\*.chm; DestDir: {app}\Help; Components: Help_Files; Flags: ignoreversion
Source: {#BIN_DIR}\Help\*.chw; DestDir: {app}\Help; Components: Help_Files; Flags: ignoreversion

;Templates
DestDir: {app}\Templates\Documents\English; Source: {#BIN_DIR}\Templates\Documents\English\*.tex; Components: Templates\English; Flags: comparetimestamp
DestDir: {app}\Templates\Documents\English advanced; Source: {#BIN_DIR}\Templates\Documents\English advanced\*.tex; Components: Templates\English; Flags: comparetimestamp
DestDir: {app}\Templates\Projects\English advanced; Source: {#BIN_DIR}\Templates\Projects\English advanced\*.tex; Components: Templates\English; Flags: comparetimestamp
DestDir: {app}\Templates\Projects\English; Source: {#BIN_DIR}\Templates\Projects\English\*.tex; Components: Templates\English; Flags: comparetimestamp

DestDir: {app}\Templates\Documents\Deutsch; Source: {#BIN_DIR}\Templates\Documents\Deutsch\*.tex; Components: Templates\Deutsch; Flags: comparetimestamp
DestDir: {app}\Templates\Documents\Deutsch erweitert; Source: {#BIN_DIR}\Templates\Documents\Deutsch erweitert\*.tex; Components: Templates\Deutsch; Flags: comparetimestamp
DestDir: {app}\Templates\Projects\Deutsch erweitert; Source: {#BIN_DIR}\Templates\Projects\Deutsch erweitert\*.tex; Components: Templates\Deutsch; Flags: comparetimestamp
DestDir: {app}\Templates\Projects\Deutsch; Source: {#BIN_DIR}\Templates\Projects\Deutsch\*.tex; Components: Templates\Deutsch; Flags: comparetimestamp

DestDir: {app}\Templates\Preview; Source: {#BIN_DIR}\Templates\Preview\*.tex; Components: Templates\Preview; Flags: comparetimestamp

;Dictionaries
DestDir: {app}\Dictionaries; Source: {#BIN_DIR}\Dictionaries\de*; Flags: comparetimestamp promptifolder; Components: Dictionaries\Deutsch
DestDir: {app}\Dictionaries; Source: {#BIN_DIR}\Dictionaries\en*; Flags: comparetimestamp promptifolder; Components: Dictionaries\English
DestDir: {app}\Dictionaries; Source: {#BIN_DIR}\Dictionaries\fr*; Flags: comparetimestamp promptifolder; Components: Dictionaries\Francais
DestDir: {app}\Dictionaries; Source: {#BIN_DIR}\Dictionaries\es*; Flags: comparetimestamp promptifolder; Components: Dictionaries\Espanol
DestDir: {app}\Dictionaries; Source: {#BIN_DIR}\Dictionaries\it*; Flags: comparetimestamp promptifolder; Components: Dictionaries\Italiano
DestDir: {app}\Dictionaries; Source: {#BIN_DIR}\Dictionaries\nl*; Flags: comparetimestamp promptifolder; Components: Dictionaries\Nederlands
DestDir: {app}\Dictionaries; Source: {#BIN_DIR}\Dictionaries\pl*; Flags: comparetimestamp promptifolder; Components: Dictionaries\Polski
DestDir: {app}\Dictionaries; Source: {#BIN_DIR}\Dictionaries\pt*; Flags: comparetimestamp promptifolder; Components: Dictionaries\Portugues
DestDir: {app}\Dictionaries; Source: {#BIN_DIR}\Dictionaries\ru*; Flags: comparetimestamp promptifolder; Components: Dictionaries\Russkij
DestDir: {app}\Dictionaries; Source: {#BIN_DIR}\Dictionaries\sv*; Flags: comparetimestamp promptifolder; Components: Dictionaries\Svenska
DestDir: {app}\Dictionaries; Source: {#BIN_DIR}\Dictionaries\uk*; Flags: comparetimestamp promptifolder; Components: Dictionaries\Ukrainska


[Icons]
Name: {group}\{#APP_ID}; Filename: {app}\TeXnicCenter.exe; WorkingDir: {userdocs}; IconIndex: 0
Name: {group}\{cm:HelpIconName}; Filename: {app}\Help\TeXnicCenter.chm; WorkingDir: {app}\Help; IconFilename: {win}\HH.EXE; IconIndex: 0; Components: Help_Files
Name: {autodesktop}\{#APP_ID}; Filename: {app}\TeXnicCenter.exe; WorkingDir: {userdocs}; Comment: TeXnicCenter; IconIndex: 0; Tasks: DesktopLink
Name: {usersendto}\{#APP_ID}; Filename: {app}\TeXnicCenter.exe; Comment: TeXnicCenter; IconIndex: 0; Tasks: SendToLink; WorkingDir: {userdocs}

[Registry]
;All keys go to HKLM for an all-users installation and to HKCU for a current-user installation (root HKA).
;Setup processes this section after [Files] and [Icons]. Before the first entry, we start the installers of MiKTeX,
;TeX Live and SumatraPDF, if selected. So our files are in place, and our registration (e.g. of .tex) comes last.

;Write infos about the installation such that all other programs can access them.
;For a current-user installation, this is the key of the user's settings. So we only remove our values.
Root: HKA; Subkey: Software\ToolsCenter; Flags: uninsdeletekeyifempty; BeforeInstall: InstallExtras
Root: HKA; Subkey: Software\ToolsCenter\{#REGNAME}; Flags: uninsdeletekeyifempty
Root: HKA; Subkey: Software\ToolsCenter\{#REGNAME}; ValueType: string; ValueName: AppPath; ValueData: {app}; Flags: uninsdeletevalue
Root: HKA; Subkey: Software\ToolsCenter\{#REGNAME}; ValueType: string; ValueName: CurrentVersion; ValueData: {#APP_VERSION}; Flags: uninsdeletevalue

;Reset the GUI workspace, i.e., the toolbars and menus and short cuts etc., if desired by the user.
;Only under the new name: the settings under the old name belong to an older version that may still be installed.
;Before this, the [Code] section copies the settings from the old name, if needed. Otherwise TeXnicCenter would
;copy them on its first start, and the old workspace would come back.
Root: HKCU; Subkey: Software\ToolsCenter\{#REGNAME}\Workspace; Flags: deletekey; Tasks: ResetWorkspace

;Remove the file types of TeXnicCenter versions installed with older setups. They are replaced by the ones below.
;If the extensions still point to them, the [Code] section redirects them to the new ones.
Root: HKA; Subkey: Software\Classes\TeXnicCenter.tex; Flags: deletekey noerror
Root: HKA; Subkey: Software\Classes\TeXnicCenter.tcp; Flags: deletekey noerror
Root: HKA; Subkey: Software\Classes\{#OLD_PROGID_PREFIX}tex; Flags: deletekey noerror
Root: HKA; Subkey: Software\Classes\{#OLD_PROGID_PREFIX}ltx; Flags: deletekey noerror
Root: HKA; Subkey: Software\Classes\{#OLD_PROGID_PREFIX}dtx; Flags: deletekey noerror
Root: HKA; Subkey: Software\Classes\{#OLD_PROGID_PREFIX}sty; Flags: deletekey noerror
Root: HKA; Subkey: Software\Classes\{#OLD_PROGID_PREFIX}ins; Flags: deletekey noerror
Root: HKA; Subkey: Software\Classes\{#OLD_PROGID_PREFIX}bib; Flags: deletekey noerror
Root: HKA; Subkey: Software\Classes\{#OLD_PROGID_PREFIX}tcp; Flags: deletekey noerror
;The old registration with Windows' "Default apps". RegisteredApplications\TeXnicCenter is redirected below.
Root: HKA; Subkey: Software\TeXnicCenter2; Flags: deletekey noerror

;File types (ProgIDs) of TeXnicCenter. Their names are taken from Shared.dll, such that Windows can show them localized.
; tex
Root: HKA; Subkey: Software\Classes\{#PROGID_PREFIX}tex; Flags: uninsdeletekey
Root: HKA; Subkey: Software\Classes\{#PROGID_PREFIX}tex; ValueType: expandsz; ValueName: FriendlyTypeName; ValueData: "@""{app}\Shared.dll"",-1001"
Root: HKA; Subkey: Software\Classes\{#PROGID_PREFIX}tex\DefaultIcon; ValueType: string; ValueData: {app}\TeXnicCenter.exe,1
Root: HKA; Subkey: Software\Classes\{#PROGID_PREFIX}tex\shell\open\command; ValueType: string; ValueData: """{app}\TeXnicCenter.exe"" ""%1"""
; ltx
Root: HKA; Subkey: Software\Classes\{#PROGID_PREFIX}ltx; Flags: uninsdeletekey
Root: HKA; Subkey: Software\Classes\{#PROGID_PREFIX}ltx; ValueType: expandsz; ValueName: FriendlyTypeName; ValueData: "@""{app}\Shared.dll"",-1002"
Root: HKA; Subkey: Software\Classes\{#PROGID_PREFIX}ltx\DefaultIcon; ValueType: string; ValueData: {app}\TeXnicCenter.exe,1
Root: HKA; Subkey: Software\Classes\{#PROGID_PREFIX}ltx\shell\open\command; ValueType: string; ValueData: """{app}\TeXnicCenter.exe"" ""%1"""
; dtx
Root: HKA; Subkey: Software\Classes\{#PROGID_PREFIX}dtx; Flags: uninsdeletekey
Root: HKA; Subkey: Software\Classes\{#PROGID_PREFIX}dtx; ValueType: expandsz; ValueName: FriendlyTypeName; ValueData: "@""{app}\Shared.dll"",-1003"
Root: HKA; Subkey: Software\Classes\{#PROGID_PREFIX}dtx\DefaultIcon; ValueType: string; ValueData: {app}\TeXnicCenter.exe,1
Root: HKA; Subkey: Software\Classes\{#PROGID_PREFIX}dtx\shell\open\command; ValueType: string; ValueData: """{app}\TeXnicCenter.exe"" ""%1"""
; sty
Root: HKA; Subkey: Software\Classes\{#PROGID_PREFIX}sty; Flags: uninsdeletekey
Root: HKA; Subkey: Software\Classes\{#PROGID_PREFIX}sty; ValueType: expandsz; ValueName: FriendlyTypeName; ValueData: "@""{app}\Shared.dll"",-1004"
Root: HKA; Subkey: Software\Classes\{#PROGID_PREFIX}sty\DefaultIcon; ValueType: string; ValueData: {app}\TeXnicCenter.exe,1
Root: HKA; Subkey: Software\Classes\{#PROGID_PREFIX}sty\shell\open\command; ValueType: string; ValueData: """{app}\TeXnicCenter.exe"" ""%1"""
; ins
Root: HKA; Subkey: Software\Classes\{#PROGID_PREFIX}ins; Flags: uninsdeletekey
Root: HKA; Subkey: Software\Classes\{#PROGID_PREFIX}ins; ValueType: expandsz; ValueName: FriendlyTypeName; ValueData: "@""{app}\Shared.dll"",-1005"
Root: HKA; Subkey: Software\Classes\{#PROGID_PREFIX}ins\DefaultIcon; ValueType: string; ValueData: {app}\TeXnicCenter.exe,1
Root: HKA; Subkey: Software\Classes\{#PROGID_PREFIX}ins\shell\open\command; ValueType: string; ValueData: """{app}\TeXnicCenter.exe"" ""%1"""
; bib
Root: HKA; Subkey: Software\Classes\{#PROGID_PREFIX}bib; Flags: uninsdeletekey
Root: HKA; Subkey: Software\Classes\{#PROGID_PREFIX}bib; ValueType: expandsz; ValueName: FriendlyTypeName; ValueData: "@""{app}\Shared.dll"",-1006"
Root: HKA; Subkey: Software\Classes\{#PROGID_PREFIX}bib\DefaultIcon; ValueType: string; ValueData: {app}\TeXnicCenter.exe,1
Root: HKA; Subkey: Software\Classes\{#PROGID_PREFIX}bib\shell\open\command; ValueType: string; ValueData: """{app}\TeXnicCenter.exe"" ""%1"""
; tcp
Root: HKA; Subkey: Software\Classes\{#PROGID_PREFIX}tcp; Flags: uninsdeletekey
Root: HKA; Subkey: Software\Classes\{#PROGID_PREFIX}tcp; ValueType: string; ValueData: {cm:LaTeXProjectTypeName}
Root: HKA; Subkey: Software\Classes\{#PROGID_PREFIX}tcp\DefaultIcon; ValueType: string; ValueData: {app}\TeXnicCenter.exe,3
Root: HKA; Subkey: Software\Classes\{#PROGID_PREFIX}tcp\shell\open\command; ValueType: string; ValueData: """{app}\TeXnicCenter.exe"" ""%1"""

;Offer TeXnicCenter in "Open with" for all its file types. This is always done and does not change the default program.
Root: HKA; Subkey: Software\Classes\.tex\OpenWithProgids; ValueType: string; ValueName: {#PROGID_PREFIX}tex; ValueData: ""; Flags: uninsdeletevalue
Root: HKA; Subkey: Software\Classes\.ltx\OpenWithProgids; ValueType: string; ValueName: {#PROGID_PREFIX}ltx; ValueData: ""; Flags: uninsdeletevalue
Root: HKA; Subkey: Software\Classes\.dtx\OpenWithProgids; ValueType: string; ValueName: {#PROGID_PREFIX}dtx; ValueData: ""; Flags: uninsdeletevalue
Root: HKA; Subkey: Software\Classes\.sty\OpenWithProgids; ValueType: string; ValueName: {#PROGID_PREFIX}sty; ValueData: ""; Flags: uninsdeletevalue
Root: HKA; Subkey: Software\Classes\.ins\OpenWithProgids; ValueType: string; ValueName: {#PROGID_PREFIX}ins; ValueData: ""; Flags: uninsdeletevalue
Root: HKA; Subkey: Software\Classes\.bib\OpenWithProgids; ValueType: string; ValueName: {#PROGID_PREFIX}bib; ValueData: ""; Flags: uninsdeletevalue
Root: HKA; Subkey: Software\Classes\.tcp\OpenWithProgids; ValueType: string; ValueName: {#PROGID_PREFIX}tcp; ValueData: ""; Flags: uninsdeletevalue

;Make TeXnicCenter the default program. Windows uses this only as long as the user has not chosen another
;program for the file type in Windows (that choice is protected and cannot be changed by a setup).
;On uninstall, the [Code] section removes these values only if they still point to TeXnicCenter.
Root: HKA; Subkey: Software\Classes\.tex; ValueType: string; ValueData: {#PROGID_PREFIX}tex; Tasks: FileAssociations
Root: HKA; Subkey: Software\Classes\.ltx; ValueType: string; ValueData: {#PROGID_PREFIX}ltx; Tasks: FileAssociations
Root: HKA; Subkey: Software\Classes\.dtx; ValueType: string; ValueData: {#PROGID_PREFIX}dtx; Tasks: FileAssociations
Root: HKA; Subkey: Software\Classes\.sty; ValueType: string; ValueData: {#PROGID_PREFIX}sty; Tasks: FileAssociations
Root: HKA; Subkey: Software\Classes\.ins; ValueType: string; ValueData: {#PROGID_PREFIX}ins; Tasks: FileAssociations
Root: HKA; Subkey: Software\Classes\.bib; ValueType: string; ValueData: {#PROGID_PREFIX}bib; Tasks: FileAssociations
;Project files belong to TeXnicCenter only. Hence, always.
Root: HKA; Subkey: Software\Classes\.tcp; ValueType: string; ValueData: {#PROGID_PREFIX}tcp

;Make "Open with" show TeXnicCenter with its proper name
Root: HKA; Subkey: Software\Classes\Applications\TeXnicCenter.exe; Flags: uninsdeletekey
Root: HKA; Subkey: Software\Classes\Applications\TeXnicCenter.exe; ValueType: string; ValueName: FriendlyAppName; ValueData: "@""{app}\Shared.dll"",-1000"
Root: HKA; Subkey: Software\Classes\Applications\TeXnicCenter.exe\SupportedTypes; ValueType: string; ValueName: .tex; ValueData: ""
Root: HKA; Subkey: Software\Classes\Applications\TeXnicCenter.exe\SupportedTypes; ValueType: string; ValueName: .ltx; ValueData: ""
Root: HKA; Subkey: Software\Classes\Applications\TeXnicCenter.exe\SupportedTypes; ValueType: string; ValueName: .dtx; ValueData: ""
Root: HKA; Subkey: Software\Classes\Applications\TeXnicCenter.exe\SupportedTypes; ValueType: string; ValueName: .sty; ValueData: ""
Root: HKA; Subkey: Software\Classes\Applications\TeXnicCenter.exe\SupportedTypes; ValueType: string; ValueName: .ins; ValueData: ""
Root: HKA; Subkey: Software\Classes\Applications\TeXnicCenter.exe\SupportedTypes; ValueType: string; ValueName: .bib; ValueData: ""
Root: HKA; Subkey: Software\Classes\Applications\TeXnicCenter.exe\SupportedTypes; ValueType: string; ValueName: .tcp; ValueData: ""

;Register with Windows' "Default apps"
Root: HKA; Subkey: {#CAPABILITIES_KEY}; Flags: uninsdeletekey
Root: HKA; Subkey: {#CAPABILITIES_KEY}; ValueType: string; ValueName: ApplicationName; ValueData: {#APP_NAME}
Root: HKA; Subkey: {#CAPABILITIES_KEY}; ValueType: string; ValueName: ApplicationDescription; ValueData: "@""{app}\Shared.dll"",-1000"
Root: HKA; Subkey: {#CAPABILITIES_KEY}; ValueType: string; ValueName: ApplicationIcon; ValueData: {app}\TeXnicCenter.exe,0
Root: HKA; Subkey: {#CAPABILITIES_KEY}\FileAssociations; ValueType: string; ValueName: .tex; ValueData: {#PROGID_PREFIX}tex
Root: HKA; Subkey: {#CAPABILITIES_KEY}\FileAssociations; ValueType: string; ValueName: .ltx; ValueData: {#PROGID_PREFIX}ltx
Root: HKA; Subkey: {#CAPABILITIES_KEY}\FileAssociations; ValueType: string; ValueName: .dtx; ValueData: {#PROGID_PREFIX}dtx
Root: HKA; Subkey: {#CAPABILITIES_KEY}\FileAssociations; ValueType: string; ValueName: .sty; ValueData: {#PROGID_PREFIX}sty
Root: HKA; Subkey: {#CAPABILITIES_KEY}\FileAssociations; ValueType: string; ValueName: .ins; ValueData: {#PROGID_PREFIX}ins
Root: HKA; Subkey: {#CAPABILITIES_KEY}\FileAssociations; ValueType: string; ValueName: .bib; ValueData: {#PROGID_PREFIX}bib
Root: HKA; Subkey: {#CAPABILITIES_KEY}\FileAssociations; ValueType: string; ValueName: .tcp; ValueData: {#PROGID_PREFIX}tcp
Root: HKA; Subkey: Software\RegisteredApplications; ValueType: string; ValueName: {#REGISTERED_APP}; ValueData: {#CAPABILITIES_KEY}; Flags: uninsdeletevalue

[Dirs]
Name: {app}\Templates\Documents; Flags: uninsalwaysuninstall
Name: {app}\Templates\Projects; Flags: uninsalwaysuninstall
Name: {app}\Templates\Preview; Flags: uninsalwaysuninstall
Name: {app}\Help; Flags: uninsalwaysuninstall; Components: Help_Files

[Run]
Filename: {app}\TeXnicCenter.exe; Description: {cm:LaunchTXC}; Flags: postinstall nowait skipifsilent
;Windows does not allow a setup to take over file types the user has assigned to another program.
;This opens the page in the Windows settings where the user can do that for TeXnicCenter.
Filename: {code:DefaultAppsSettingsUri}; Description: {cm:OpenDefaultApps}; Flags: postinstall shellexec nowait skipifsilent; Tasks: FileAssociations




#ifdef Debug
  #expr SaveToFile(AddBackslash(SourcePath) + "Preprocessed.iss")
#endif

[Code]
const
	VCRedistKey = 'SOFTWARE\Microsoft\VisualStudio\14.0\VC\Runtimes\x64';
	ProgIDPrefix = '{#PROGID_PREFIX}';
	UserSettingsKey = 'Software\ToolsCenter\{#REGNAME}';
	OldUserSettingsKey = 'Software\ToolsCenter\{#OLD_REGNAME}';

	UninstallKey = 'SOFTWARE\Microsoft\Windows\CurrentVersion\Uninstall\';
	MiKTeXFileName = 'basic-miktex-x64.exe';
	TeXLiveFileName = 'install-tl-windows.exe';
	SumatraFileName = 'SumatraPDF-install.exe';

var
	bVCRedistChecked: Boolean;
	bVCRedistNeeded: Boolean;
	bRestartNeeded: Boolean;
	DownloadPage: TDownloadWizardPage;
	bMiKTeXDownloaded: Boolean;
	bTeXLiveDownloaded: Boolean;
	bSumatraDownloaded: Boolean;


//-------------------------------------------
// Microsoft Visual C++ Runtime
//-------------------------------------------

//Returns true, if the VC++ runtime is not installed or older than what TeXnicCenter needs.
//Used as Check function for the download in [Files]. We look only once into the registry.
function VCRedistNeedsInstall: Boolean;
var
	Installed, Major, Minor: Cardinal;
begin
	if not bVCRedistChecked then
	begin
		bVCRedistNeeded := True;
		if RegQueryDWordValue(HKLM64, VCRedistKey, 'Installed', Installed) and (Installed = 1)
			and RegQueryDWordValue(HKLM64, VCRedistKey, 'Major', Major)
			and RegQueryDWordValue(HKLM64, VCRedistKey, 'Minor', Minor) then
		begin
			bVCRedistNeeded := (Major < {#VCREDIST_MIN_MAJOR}) or ((Major = {#VCREDIST_MIN_MAJOR}) and (Minor < {#VCREDIST_MIN_MINOR}));
			Log(Format('Found VC++ runtime %d.%d', [Major, Minor]));
		end
		else
			Log('VC++ runtime not found');

		bVCRedistChecked := True;
	end;

	Result := bVCRedistNeeded;
end;


//Shows a custom message as status during the installation.
procedure SetStatus(MessageName: String);
begin
	WizardForm.StatusLabel.Caption := CustomMessage(MessageName);
end;


//Runs the downloaded VC++ runtime installer. Called right after the download.
//We use ShellExec, because the runtime installer requires administrative rights:
//in a current-user installation, Windows asks the user for elevation.
procedure InstallVCRedist;
var
	FileName: String;
	ResultCode: Integer;
begin
	SetStatus('InstallingVCRedist');
	FileName := ExpandConstant('{tmp}\vc_redist.x64.exe');

	if not ShellExec('', FileName, '/install /quiet /norestart', '', SW_SHOW, ewWaitUntilTerminated, ResultCode) then
	begin
		//ShellExec returns the Windows error code (e.g. 1223, if the user declined the elevation)
		Log(Format('VC++ runtime installer could not be started: %d', [ResultCode]));
	end
	else
		Log(Format('VC++ runtime installer returned %d', [ResultCode]));

	case ResultCode of
		0, 1638: ; //Installed, or a newer version is installed already
		3010: bRestartNeeded := True; //Installed, but Windows needs a restart
	else
		SuppressibleMsgBox(FmtMessage(CustomMessage('VCRedistFailed'), [IntToStr(ResultCode), '{#VCREDIST_URL}']), mbError, MB_OK, IDOK);
	end;
end;


function NeedRestart: Boolean;
begin
	Result := bRestartNeeded;
end;


//---------------------------------------------------------------
// Additional software: MiKTeX, TeX Live and SumatraPDF
//---------------------------------------------------------------

//Returns true, if a program has registered itself for uninstall under the given name,
//for the current user or for all users (64-bit or 32-bit).
function IsUninstallKeyPresent(Name: String): Boolean;
begin
	Result := RegKeyExists(HKCU, UninstallKey + Name)
		or RegKeyExists(HKLM64, UninstallKey + Name)
		or RegKeyExists(HKLM32, UninstallKey + Name);
end;


//Returns true, if the given file type of TeX Live exists and its program lies next to latex.exe.
//The command looks like this: "C:\texlive\2026\bin\windows\dviout.exe" "%1"
function IsTeXLiveFileType(RootKey: Integer; ProgID: String): Boolean;
var
	Command, Dir: String;
	QuotePos: Integer;
begin
	Result := False;
	if not RegQueryStringValue(RootKey, 'Software\Classes\' + ProgID + '\shell\open\command', '', Command) then exit;

	//Take the program path: the first quoted part, or everything up to the first blank
	if Copy(Command, 1, 1) = '"' then
	begin
		Delete(Command, 1, 1);
		QuotePos := Pos('"', Command);
	end
	else
		QuotePos := Pos(' ', Command);

	if QuotePos > 0 then Command := Copy(Command, 1, QuotePos - 1);
	Dir := ExtractFileDir(Command);
	Result := (Dir <> '') and FileExists(AddBackslash(Dir) + 'latex.exe');
end;


//Returns true, if TeX Live is installed. We look for it like TeXnicCenter's output wizard does:
//TeX Live registers file types for its viewers and editors, named by the year of the release.
//Like the output wizard, we look at the current user and at all users.
function IsTeXLiveInstalled: Boolean;
var
	Year, i: Integer;
	ProgIDs: array [0..2] of String;
begin
	Result := False;
	ProgIDs[0] := 'TL.DVIOUT.view.';
	ProgIDs[1] := 'TL.PSViewer.view.';
	ProgIDs[2] := 'TL.TeXworks.edit.';

	for Year := 2024 to 2040 do
	begin
		for i := 0 to 2 do
		begin
			if IsTeXLiveFileType(HKCU, ProgIDs[i] + IntToStr(Year)) or IsTeXLiveFileType(HKLM, ProgIDs[i] + IntToStr(Year)) then
			begin
				Log(Format('Found TeX Live %d', [Year]));
				Result := True;
				exit;
			end;
		end;
	end;
end;


//Returns true, if a LaTeX distribution is installed: MiKTeX or TeX Live is found, or latex.exe is in the PATH
//(TeX Live and MiKTeX put themselves there). We do not offer to install MiKTeX or TeX Live then.
function IsTeXInstalled: Boolean;
begin
	Result := IsUninstallKeyPresent('MiKTeX') or IsTeXLiveInstalled or (FileSearch('latex.exe', GetEnv('PATH')) <> '');
end;


//Returns true, if SumatraPDF is installed, for the current user or for all users.
//TeXnicCenter's output wizard finds it by the same key.
function IsSumatraInstalled: Boolean;
begin
	Result := IsUninstallKeyPresent('SumatraPDF');
end;


//Returns the link to the latest 64-bit installer of SumatraPDF.
//We read it from the download page, which links it as "/dl/rel/<version>/SumatraPDF-<version>-64-install.exe".
//If the page cannot be downloaded or has changed, we use the fixed link from the top of this script.
function FindSumatraURL: String;
var
	Page: AnsiString;
	Link: String;
	EndPos, StartPos: Integer;
begin
	Result := '{#SUMATRA_URL}';

	try
		DownloadTemporaryFile('{#SUMATRA_PAGE}', 'sumatra-download.html', '', nil);
		if LoadStringFromFile(ExpandConstant('{tmp}\sumatra-download.html'), Page) then
		begin
			//Find the end of the link, then go back to the quote in front of it
			EndPos := Pos('-64-install.exe', Page);
			if EndPos > 0 then
			begin
				EndPos := EndPos + Length('-64-install.exe');
				StartPos := EndPos - 1;
				while (StartPos > 1) and (Page[StartPos - 1] <> '"') and (Page[StartPos - 1] <> '''') do
				begin
					StartPos := StartPos - 1;
				end;

				Link := Copy(Page, StartPos, EndPos - StartPos);
				if Copy(Link, 1, 1) = '/' then Link := '{#SUMATRA_SITE}' + Link;
				if Copy(Link, 1, 8) = 'https://' then Result := Link;
			end;
		end;
	except
		Log('Could not read the SumatraPDF download page: ' + GetExceptionMessage);
	end;

	Log('SumatraPDF installer: ' + Result);
end;


//Downloads one installer to {tmp} and shows the progress on the download page.
//If the download fails, we ask whether to continue without this program.
//Returns false, if the user wants to stay on the Ready page instead.
function DownloadExtra(Name, Url, FileName, HomePage: String; var bDownloaded: Boolean): Boolean;
begin
	Result := True;
	if bDownloaded then exit;

	DownloadPage.Clear;
	DownloadPage.Add(Url, FileName, '');
	try
		DownloadPage.Download;
		bDownloaded := True;
	except
		Log(Format('Downloading %s failed: %s', [Name, GetExceptionMessage]));
		Result := SuppressibleMsgBox(FmtMessage(CustomMessage('DownloadFailed'), [Name, GetExceptionMessage, HomePage]),
			mbError, MB_YESNO, IDYES) = IDYES;
	end;
end;


//Starts a downloaded installer and waits until the user has finished it. The progress bar keeps moving in the meantime.
//The installer shows its own wizard, where the user chooses all options, e.g. whether to install for all users.
//We use ShellExec, so that Windows asks for elevation, if an installer needs it.
//The exit code is only logged: it is not an error, if the user cancels that installer.
procedure InstallExtra(Name, FileName, StatusMessage, HomePage: String);
var
	ResultCode: Integer;
begin
	SetStatus(StatusMessage);
	WizardForm.ProgressGauge.Style := npbstMarquee;
	try
		if ShellExec('', ExpandConstant('{tmp}\') + FileName, '', '', SW_SHOW, ewWaitUntilTerminated, ResultCode) then
			Log(Format('%s installer returned %d', [Name, ResultCode]))
		else
		begin
			Log(Format('%s installer could not be started: %d', [Name, ResultCode]));
			SuppressibleMsgBox(FmtMessage(CustomMessage('ExtraInstallFailed'), [Name, IntToStr(ResultCode), HomePage]), mbError, MB_OK, IDOK);
		end;
	finally
		WizardForm.ProgressGauge.Style := npbstNormal;
	end;
end;


//Starts the installers of the downloaded programs, one after the other.
//Called after TeXnicCenter's files are installed, but before its registry entries (BeforeInstall of the first
//entry in [Registry]): these programs may register the same file types (e.g. .tex), and ours shall come last.
procedure InstallExtras;
begin
	if bMiKTeXDownloaded then InstallExtra('MiKTeX', MiKTeXFileName, 'InstallingMiKTeX', '{#MIKTEX_PAGE}');
	if bTeXLiveDownloaded then InstallExtra('TeX Live', TeXLiveFileName, 'InstallingTeXLive', '{#TEXLIVE_PAGE}');
	if bSumatraDownloaded then InstallExtra('SumatraPDF', SumatraFileName, 'InstallingSumatra', '{#SUMATRA_PAGE}');
end;


procedure InitializeWizard;
begin
	DownloadPage := CreateDownloadPage(CustomMessage('DownloadingExtras'), CustomMessage('DownloadingExtrasDesc'), nil);
	DownloadPage.ShowBaseNameInsteadOfUrl := True;
end;


//The selected programs are downloaded when the user clicks "Install" on the Ready page.
//In a silent installation, Setup calls this as well.
function NextButtonClick(CurPageID: Integer): Boolean;
begin
	Result := True;
	if (CurPageID <> wpReady) or not (WizardIsTaskSelected('InstallMiKTeX') or WizardIsTaskSelected('InstallTeXLive')
		or WizardIsTaskSelected('InstallSumatra')) then exit;

	DownloadPage.Show;
	try
		if WizardIsTaskSelected('InstallMiKTeX') then
			Result := DownloadExtra('MiKTeX', '{#MIKTEX_URL}', MiKTeXFileName, '{#MIKTEX_PAGE}', bMiKTeXDownloaded);

		if Result and WizardIsTaskSelected('InstallTeXLive') then
			Result := DownloadExtra('TeX Live', '{#TEXLIVE_URL}', TeXLiveFileName, '{#TEXLIVE_PAGE}', bTeXLiveDownloaded);

		if Result and WizardIsTaskSelected('InstallSumatra') and not bSumatraDownloaded then
			Result := DownloadExtra('SumatraPDF', FindSumatraURL, SumatraFileName, '{#SUMATRA_PAGE}', bSumatraDownloaded);
	finally
		DownloadPage.Hide;
	end;
end;


//-------------------------------------------
// File associations
//-------------------------------------------

//Returns the link to the Windows settings page "Default apps" for TeXnicCenter.
function DefaultAppsSettingsUri(Param: String): String;
begin
	if IsAdminInstallMode then
		Result := 'ms-settings:defaultapps?registeredAppMachine={#REGISTERED_APP}'
	else
		Result := 'ms-settings:defaultapps?registeredAppUser={#REGISTERED_APP}';
end;


//Older setups used the file types TeXnicCenter.tex and TeXnicCenter.tcp.
//If an extension still points to them, we let it point to the new file type.
procedure MigrateOldFileType(Extension, OldProgID: String);
var
	Value: String;
begin
	if RegQueryStringValue(HKA, 'Software\Classes\.' + Extension, '', Value) and (CompareText(Value, OldProgID) = 0) then
	begin
		RegWriteStringValue(HKA, 'Software\Classes\.' + Extension, '', ProgIDPrefix + Extension);
		Log('Migrated .' + Extension + ' from ' + OldProgID);
	end;
end;


//Returns true, if the given file type (ProgID) opens TeXnicCenter.
function IsTeXnicCenterFileType(ProgID: String): Boolean;
var
	Command: String;
begin
	Result := RegQueryStringValue(HKA, 'Software\Classes\' + ProgID + '\shell\open\command', '', Command)
		and (Pos('TEXNICCENTER.EXE', Uppercase(Command)) > 0);
end;


//Older versions of TeXnicCenter registered the file types LaTeX.Document and TeXnicCenter.Project themselves
//on every start. This is now done by the setup only. We redirect the extensions to our file types and
//remove the old ones, but only if they really belong to TeXnicCenter (LaTeX.Document is a rather generic name).
procedure MigrateAppFileTypes;
var
	Value: String;
begin
	if IsTeXnicCenterFileType('LaTeX.Document') then
	begin
		MigrateOldFileType('tex', 'LaTeX.Document');
		MigrateOldFileType('ltx', 'LaTeX.Document');
		MigrateOldFileType('dtx', 'LaTeX.Document');
		MigrateOldFileType('sty', 'LaTeX.Document');
		MigrateOldFileType('ins', 'LaTeX.Document');

		//We do not register .cls. It must not point to the removed file type.
		if RegQueryStringValue(HKA, 'Software\Classes\.cls', '', Value) and (CompareText(Value, 'LaTeX.Document') = 0) then
			RegDeleteValue(HKA, 'Software\Classes\.cls', '');

		RegDeleteKeyIncludingSubkeys(HKA, 'Software\Classes\LaTeX.Document');
		Log('Removed the file type LaTeX.Document');
	end;

	if IsTeXnicCenterFileType('TeXnicCenter.Project') then
	begin
		MigrateOldFileType('tcp', 'TeXnicCenter.Project');
		RegDeleteKeyIncludingSubkeys(HKA, 'Software\Classes\TeXnicCenter.Project');
		Log('Removed the file type TeXnicCenter.Project');
	end;
end;


//On uninstall: removes the default program of an extension, if it is still TeXnicCenter.
//Removes the extension key as well, if nothing else is left in it.
procedure RemoveFileType(Extension: String);
var
	Key, Value: String;
begin
	Key := 'Software\Classes\.' + Extension;

	if RegQueryStringValue(HKA, Key, '', Value) and (CompareText(Value, ProgIDPrefix + Extension) = 0) then
		RegDeleteValue(HKA, Key, '');

	RegDeleteKeyIfEmpty(HKA, Key + '\OpenWithProgids');
	RegDeleteKeyIfEmpty(HKA, Key);
end;


//-------------------------------------------
// Setup and uninstall steps
//-------------------------------------------

//Copies the settings of the user running the setup from the old registry key to the new one,
//if there are no settings under the new name yet. TeXnicCenter does the same on its first start.
//We need it here, so that resetting the workspace is not undone by that copy. The old key is kept.
procedure CopySettingsFromOldRegistryKey;
var
	ResultCode: Integer;
begin
	if RegKeyExists(HKCU, UserSettingsKey + '\Settings') or not RegKeyExists(HKCU, OldUserSettingsKey) then exit;

	if Exec(ExpandConstant('{sys}\reg.exe'), 'copy "HKCU\' + OldUserSettingsKey + '" "HKCU\' + UserSettingsKey + '" /s /f',
		'', SW_HIDE, ewWaitUntilTerminated, ResultCode) and (ResultCode = 0) then
		Log('Copied the settings from ' + OldUserSettingsKey)
	else
		Log(Format('Copying the settings from %s failed: %d', [OldUserSettingsKey, ResultCode]));
end;


procedure CurStepChanged(CurStep: TSetupStep);
begin
	if (CurStep = ssInstall) and WizardIsTaskSelected('ResetWorkspace') then
		CopySettingsFromOldRegistryKey;

	if CurStep = ssPostInstall then
	begin
		MigrateOldFileType('tex', 'TeXnicCenter.tex');
		MigrateOldFileType('tcp', 'TeXnicCenter.tcp');
		MigrateOldFileType('tex', '{#OLD_PROGID_PREFIX}tex');
		MigrateOldFileType('ltx', '{#OLD_PROGID_PREFIX}ltx');
		MigrateOldFileType('dtx', '{#OLD_PROGID_PREFIX}dtx');
		MigrateOldFileType('sty', '{#OLD_PROGID_PREFIX}sty');
		MigrateOldFileType('ins', '{#OLD_PROGID_PREFIX}ins');
		MigrateOldFileType('bib', '{#OLD_PROGID_PREFIX}bib');
		MigrateOldFileType('tcp', '{#OLD_PROGID_PREFIX}tcp');
		MigrateAppFileTypes;
	end;
end;


procedure CurUninstallStepChanged(CurUninstallStep: TUninstallStep);
begin
	if CurUninstallStep = usPostUninstall then
	begin
		//The [Registry] entries are gone now. Clean up the file extensions.
		RemoveFileType('tex');
		RemoveFileType('ltx');
		RemoveFileType('dtx');
		RemoveFileType('sty');
		RemoveFileType('ins');
		RemoveFileType('bib');
		RemoveFileType('tcp');

		//The personal settings of the user running the uninstaller. We ask, since they may want to keep them
		//for a later installation. In a silent uninstall, they are kept.
		if not UninstallSilent and RegKeyExists(HKCU, UserSettingsKey) then
		begin
			if SuppressibleMsgBox(CustomMessage('UninstallUserSettings'), mbConfirmation, MB_YESNO or MB_DEFBUTTON2, IDNO) = IDYES then
			begin
				RegDeleteKeyIncludingSubkeys(HKCU, UserSettingsKey);
				RegDeleteKeyIfEmpty(HKCU, 'Software\ToolsCenter');
				Log('Removed the user settings');
			end;
		end;
	end;
end;
