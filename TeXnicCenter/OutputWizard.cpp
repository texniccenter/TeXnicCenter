/********************************************************************
 *
 * This file is part of the TeXnicCenter-system
 *
 * Copyright (C) 1999-2000 Sven Wiegand
 * Copyright (C) 2000-$CurrentYear$ ToolsCenter
 *
 * This program is free software; you can redistribute it and/or
 * modify it under the terms of the GNU General Public License as
 * published by the Free Software Foundation; either version 2 of
 * the License, or (at your option) any later version.
 *
 * This program is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE. See the GNU
 * General Public License for more details.
 *
 * You should have received a copy of the GNU General Public License
 * along with this program; if not, write to the Free Software
 * Foundation, Inc., 675 Mass Ave, Cambridge, MA 02139, USA.
 *
 * If you have further questions or if you want to support
 * further TeXnicCenter development, visit the TeXnicCenter-homepage
 *
 *    http://www.ToolsCenter.org
 *
 *********************************************************************/

/********************************************************************
 *
 * $Id$
 *
 ********************************************************************/

#include "stdafx.h"

#include <array>
#include <vector>

#include "resource.h"
#include "OutputWizard.h"
#include "FontOccManager.h"
#include "RegistryStack.h"
#include "TeXnicCenter.h"

#ifdef _DEBUG
#define new DEBUG_NEW
#undef THIS_FILE
static char THIS_FILE[] = __FILE__;
#endif

/**
 * @brief Generates a string literal that identifies the MiKTeX Yap settings
 *        registry key.
 *
 * @param version MiKTeX version, e.g. 2.9.
 */
#define MIKTEX_YAP_SETTINGS_REG_KEY(version) \
	_T("Software\\MiKTeX.org\\MiKTeX\\") _T(#version) _T("\\Yap\\Settings")

namespace
{
	/// XeLaTeX executable name.
	LPCTSTR const XeLaTeXFileName = _T("xelatex.exe");

	/// LuaLaTeX executable name.
	LPCTSTR const LuaLaTeXFileName = _T("lualatex.exe");

	bool IsAcrobat(const CString& fn)
	{
		LPCTSTR const AcrobatFileNames[] = {_T("acrord32"),_T("acrobat"),0};
		bool result = false;

		const CString title = CPathTool::GetFileTitle(fn);

		for (LPCTSTR const* p = AcrobatFileNames; *p && !result; ++p)
			if (!title.CompareNoCase(*p))
				result = true; // Match

		return result;
	}

	const CString GetProfileName(const CString& name)
	{
		CString text = name;

#ifdef UNICODE
#pragma warning(push)
#pragma warning(disable: 4428) // universal-character-name encountered in source
		const wchar_t* ch = L"\u21E8"; // Some nice arrow, only for Vista or higher
		text.Replace(_T("=>"),ch);
#pragma warning(pop)
#endif // UNICODE
		return text;
	}

	const CString GetProfileName(UINT id)
	{
		return GetProfileName(CString(MAKEINTRESOURCE(id)));
	}

	bool IsSumatraPDF(const CString& strViewer )
	{
		return CPathTool::GetFileTitle(strViewer).CompareNoCase(_T("SumatraPDF")) == 0;
	}

	/**
	 * @brief The default placeholder used for LaTeX, PDFLaTeX, etc.
	 */
	LPCTSTR const defaultInputPlaceholder = _T("\"%wm\"");
}


IMPLEMENT_DYNAMIC(COutputWizard,CPropertySheet)

BEGIN_MESSAGE_MAP(COutputWizard,CPropertySheet)
END_MESSAGE_MAP()


COutputWizard::COutputWizard(CProfileMap &profiles,CWnd* pParentWnd)
: CPropertySheet(_T(""),pParentWnd,0)
, m_profiles(profiles)
, m_wndPageDviViewer(this,IDD_OUTPUTWIZARD_DVIVIEWER,IDS_WIZARD_CONFIGURE_DVI)
, m_wndPagePsViewer(this,IDD_OUTPUTWIZARD_PSVIEWER,IDS_WIZARD_CONFIGURE_PS)
, m_wndPagePdfViewer(this,IDD_OUTPUTWIZARD_PDFVIEWER,IDS_WIZARD_CONFIGURE_PDF)
, m_bLatexInstalled(false)
, m_bDvipsInstalled(false)
, m_bPdfLatexInstalled(false)
, m_bGhostscriptInstalled(false)
, m_bGhostscriptViaPS2PDF(false)
, m_wndPageWelcome(this)
, m_wndPageMikTex(this)
, m_wndPageFinish(this)
, m_wndPageDistributionPath(this)
, dvipdfm_installed_(false)
, sumatra_installed_(false)
, xelatexInstalled_(false)
, lualatexInstalled_(false)
, distribution_(Unknown)
{
	AddPage(&m_wndPageWelcome);
	AddPage(&m_wndPageMikTex);
	AddPage(&m_wndPageDistributionPath);
	AddPage(&m_wndPageDviViewer);
	AddPage(&m_wndPagePsViewer);
	AddPage(&m_wndPagePdfViewer);
	AddPage(&m_wndPageFinish);

	SetWizardMode();

	m_psh.dwFlags &= ~PSH_HASHELP;

	m_psh.dwFlags &= ~PSH_WIZARD97;
	m_psh.dwFlags |= PSH_AEROWIZARD | PSH_WIZARD;
}

COutputWizard::~COutputWizard()
{
}

void COutputWizard::OnBack()
{
	SetActivePage(m_stackPageHistory.top());
	m_stackPageHistory.pop();
}

void COutputWizard::OnNext()
{
	//GetActivePage()->UpdateData();
	int index;

	if (GetTabControl())
		index = GetActiveIndex();
	else
	{
		index = -1;
		CPropertyPage* p = GetActivePage();

		for (int i = 0; i < m_pages.GetCount() && index == -1; ++i)
			if (m_pages[i] == p)
				index = i;
	}

	if (index != -1)
		m_stackPageHistory.push(index);

	switch (m_stackPageHistory.top())
	{
		case pageWelcome:
			LookForDistribution();
			break;
		case pageMikTex:
			if (m_wndPageMikTex.m_nChoice == COutputWizardMiKTeX::yes && LookForLatex())
				LookForDviViewer();
			else
				SetActivePage(pageDistributionPath);
			break;
		case pageDistributionPath:
			if (LookForLatex())
				LookForDviViewer();
			else
				m_stackPageHistory.pop();
			break;
		case pageDviViewer:
			LookForPs();
			break;
		case pagePsViewer:
			LookForPdf();
			break;
		case pagePdfViewer:
			ShowInformation();
			break;
		default:
			ASSERT(false);
	}
}

void COutputWizard::OnFinish()
{
	GenerateOutputProfiles();
	EndDialog(IDOK);
}

INT_PTR COutputWizard::DoModal()
{
	return CPropertySheet::DoModal();
}

BOOL COutputWizard::OnInitDialog()
{
	BOOL bResult = CPropertySheet::OnInitDialog();

	return bResult;
}

CString COutputWizard::FindApplicationForDocType(LPCTSTR lpszExt)
{
	HKEY hKey = NULL;
	LONG lResult;
	DWORD dwType,dwSize;
	CString strValue;

	try
	{
		lResult = RegOpenKeyEx(HKEY_CLASSES_ROOT,lpszExt,0,KEY_READ,&hKey);
		if (lResult != ERROR_SUCCESS)
			throw false;

		dwSize = 0;
		lResult = RegQueryValueEx(hKey,NULL,NULL,&dwType,NULL,&dwSize);
		if (lResult != ERROR_SUCCESS || !dwSize || dwType != REG_SZ)
			throw false;

		lResult = RegQueryValueEx(hKey,NULL,NULL,&dwType,(LPBYTE)strValue.GetBuffer(dwSize),&dwSize);
		strValue.ReleaseBuffer();
		RegCloseKey(hKey);

		lResult = RegOpenKeyEx(HKEY_CLASSES_ROOT,CPathTool::Cat(strValue,_T("shell\\open\\command")),0,KEY_READ,&hKey);
		if (lResult != ERROR_SUCCESS)
			throw false;

		dwSize = 0;
		lResult = RegQueryValueEx(hKey,NULL,NULL,&dwType,NULL,&dwSize);
		if (lResult != ERROR_SUCCESS || !dwSize || dwType != REG_SZ)
			throw false;

		lResult = RegQueryValueEx(hKey,NULL,NULL,&dwType,(LPBYTE)strValue.GetBuffer(dwSize),&dwSize);
		strValue.ReleaseBuffer();
		RegCloseKey(hKey);
	}
	catch (...)
	{
		if (hKey)
			RegCloseKey(hKey);

		return _T("");
	}

	// remove command line options from the end of the command
	CString oldstr = strValue;
	strValue.MakeUpper();

	int nIndex = strValue.Find(_T(".EXE"));

	if (nIndex < 0)
		nIndex = strValue.Find(_T(".COM"));

	oldstr = oldstr.Left(nIndex + 4);

	if (oldstr.GetLength() > 0 && oldstr[0] == _T('"'))
		oldstr = oldstr.Right(oldstr.GetLength() - 1);

	return oldstr;
}

const CString COutputWizard::ReadStringFromRegistry( bool bAdmin, const CString& Path, const CString& Key )
{
	CString retval;
	CSettingsStore Reg(bAdmin,true);

	if (Reg.Open(Path))
	{
		if (!Reg.Read(Key,retval))
		{
			retval.Empty(); //Just to be sure
		}

		Reg.Close();
	}

	return retval;
}

void COutputWizard::LookForDistribution()
{
	//Get installation path of MiKTeX
	//Where did miktex wrote its stuff?
	// ==> mikTeX Install Options: 'install only for me' and 'install for all'
	// User HKCU is preferred
	//
	// We prefer mikTeX 2.5 over mikTeX 2.4, i.e., newer versions are prefered
	//
	//	==> Tested with miktex up to version 25.12 12/31/2025
	//
	CString strPath = FindMiKTeXInstallLocation();

	// Look for TeX Live: tested with TeX Live 2026
	if (strPath.IsEmpty())
	{
		strPath = FindTeXLiveInstallLocation();

		if (!strPath.IsEmpty())
			distribution_ = TeXLive;
		else
			distribution_ = Unknown;
	}
	else
	{
		distribution_ = MiKTeX;
	}

	//Did we find a path?
	if (strPath.IsEmpty())
	{
		SetActivePage(pageDistributionPath);
		return;
	}

	//Yes, everything is fine.
	m_wndPageDistributionPath.m_strPath = strPath;

	SetActivePage(pageMikTex);
}

BOOL COutputWizard::LookForLatex()
{
	CFileFind ff;

	if (!ff.FindFile(GetDistributionFilePath(_T("latex.exe"))))
	{
		AfxMessageBox(STE_OUTPUTWIZARD_NOLATEX,MB_ICONSTOP | MB_OK);
		m_bLatexInstalled = false;
	}
	else
	{
		ff.Close();
		m_bLatexInstalled = true;
	}

	if (m_bLatexInstalled) {
		// Now, look for dvipdfm.exe
		const CString path = GetDistributionFilePath(_T("dvipdfm.exe"));

		if (CPathTool::Exists(path)) {
			dvipdfm_installed_ = true;
			dvipdfm_path_ = path;
		}
	}

	xelatexInstalled_ = IsCompilerAvailable(XeLaTeXFileName);
	lualatexInstalled_ = IsCompilerAvailable(LuaLaTeXFileName);

	return m_bLatexInstalled;
}

void COutputWizard::LookForDviViewer()
{
	// Find standard-viewer for dvi
	CString strViewer = FindApplicationForDocType(_T(".dvi"));

	if (strViewer.IsEmpty())
	{
		SetActivePage(pageDviViewer);
		return;
	}

	// we have found a viewer

	// is it yap?
	m_wndPageDviViewer.m_strPath = strViewer;

	strViewer.MakeUpper();

	if (!strViewer.Find(_T("YAP.EXE")))
	{
		// let user make his configuration
		SetActivePage(pageDviViewer);

		return;
	}

	// yes, it is YAP!
	m_wndPageDviViewer.m_strSingleInstanceOption = _T("-1");
	m_wndPageDviViewer.m_strForwardSearchOption = _T("-s %l\"%Wc\"");

	//Let's do the YAP inverse search configuration
	/* NOTE: YAP's configuration is a little bit strange here.
			The effective setting is in the registry as we use it below.
			This denotes the active editor. However, this string is not
			shown in the UI of YAP. There we see the configuration of "editors.ini"
			as it can be found in "D:\Dokumente und Einstellungen\All Users\Anwendungsdaten\MiKTeX\2.5\miktex\config" or similar.
			If the user opens YAP's options dialog then she will not see TeXnicCenter - though they work together.

			Might be that it would be nicer to add an entry to editors.ini.

			==> Tested with miktex up to version 2.6

			Update June 2013:
			The registry entry is not read anymore by miktex 2.9.
			One would need to add something to
				D:\Users\weinkauf\AppData\Roaming\MiKTeX\2.9\miktex\config\yap.ini
			or
				D:\Users\weinkauf\AppData\Roaming\MiKTeX\2.9\miktex\config\editors.ini

			Obviously, this is a bad idea and we won't do it just like that. Anyway, miktex may adapt to us as I sent a patch.
	 */
	CSettingsStore reg(false,false);

	if (reg.Open(MIKTEX_YAP_SETTINGS_REG_KEY(2.9)) //miktex 2.9
		|| reg.Open(MIKTEX_YAP_SETTINGS_REG_KEY(2.8)) //miktex 2.8
		|| reg.Open(MIKTEX_YAP_SETTINGS_REG_KEY(2.7)) //miktex 2.7
		|| reg.Open(MIKTEX_YAP_SETTINGS_REG_KEY(2.6)) //miktex 2.6
		|| reg.Open(MIKTEX_YAP_SETTINGS_REG_KEY(2.5)) //miktex 2.5
		|| reg.Open(_T("Software\\MiK\\MiKTeX\\CurrentVersion\\Yap\\Settings"))) //miktex 2.4 and earlier
	{
		CString strEditor;
		reg.Read(_T("Editor"),strEditor);
		strEditor.MakeUpper();

		const CString Module = theApp.GetModuleFileName();
		CString ModuleUpper(Module);
		ModuleUpper.MakeUpper();

		if (strEditor.IsEmpty() || // No editor defined
			(strEditor.Find(ModuleUpper) < 0 && // if Editor is not this TXC and...
			(AfxMessageBox(STE_OUTPUTWIZARD_YAPCONFIG,MB_ICONQUESTION | MB_YESNO) == IDYES))) // ...the user wants us to overwrite
		{
			strEditor = Module;
			strEditor += _T(" /ddecmd \"[goto('%f', '%l')]\"");
			reg.Write(_T("Editor"),strEditor);
		}

		reg.Close();
	}

	LookForPs();
}

void COutputWizard::LookForPs()
{
	// Let's see, if dvips is installed, otherwise, we won't need
	// a postscript-viewer
	CFileFind ff;

	if (!ff.FindFile(GetDistributionFilePath(_T("dvips.exe"))))
	{
		m_bDvipsInstalled = false;

		// There is no dvips, so we don't need any ps-viewer
		// lets look for pdf
		LookForPdf();
		return;
	}

	ff.Close();

	m_bDvipsInstalled = true;

	// DVIPS is installed
	// is there a registered viewer?
	CString strPSViewer = FindApplicationForDocType(_T(".ps"));
	m_wndPagePsViewer.m_strPath = strPSViewer;

	strPSViewer.MakeUpper();
	if (strPSViewer.Find(_T("GSVIEW32.EXE")) > -1 || strPSViewer.Find(_T("GSVIEW64.EXE")) > -1)
	{
		m_wndPagePsViewer.m_strSingleInstanceOption = _T("-e");

		LookForPdf();
	}
	else
	{
		// let the user make the configuration
		SetActivePage(pagePsViewer);
	}
}

void COutputWizard::LookForPdf()
{
	// Let's see, if pdflatex is installed
	CFileFind ff;
	m_bPdfLatexInstalled = false;

	if (ff.FindFile(GetDistributionFilePath(_T("pdflatex.exe"))))
	{
		m_bPdfLatexInstalled = true;
	}

	ff.Close();

	//Lets see, if Ghostscript is installed
	// We find the Ghostscript dll in the registry here:
	//  Path: HKEY_LOCAL_MACHINE\SOFTWARE\AFPL Ghostscript\<version>
	//  Path: HKEY_LOCAL_MACHINE\SOFTWARE\GPL Ghostscript\<version>
	//  Entry: GS_DLL=f:\prog\gstools\gs\gs8.12\bin\gsdll32.dll
	// We need the directory of GS_DLL. There we find gswin32c.exe or gswin64c.exe.
	m_bGhostscriptInstalled = false;
	RegistryStack gsReg(true,true); //HKEY_LOCAL_MACHINE, ReadOnly

	if (gsReg.Open(_T("SOFTWARE\\GPL Ghostscript")) ||
			gsReg.Open(_T("SOFTWARE\\AFPL Ghostscript")))
	{
		// Read the subkeys - i.e. subfolders under "GPL|AFPL Ghostscript"
		CStringArray SubKeys;
		ReadSubKeys(gsReg.GetRegKey(),SubKeys);

		//We look for the newest version
		int idGSVersionSubKey = -1;
		int gsMajorVersion = -1;
		int gsMinorVersion = -1;

		for (int i = 0; i < SubKeys.GetSize(); i++)
		{
			int idxPoint = SubKeys[i].Find(_T('.'));

			if (idxPoint <= 0)
				continue;

			int gsMajorVersionThis = _ttoi(SubKeys[i].Left(idxPoint));
			int gsMinorVersionThis = _ttoi(SubKeys[i].Right(SubKeys[i].GetLength() - idxPoint - 1));

			// (8.12 vs. 8.11) 80012 > 80011;  (8.12 at init) 80012 > -10001
			if ((gsMajorVersionThis * 10000 + gsMinorVersionThis) > (gsMajorVersion * 10000 + gsMinorVersion))
			{
				idGSVersionSubKey = i;
				gsMajorVersion = gsMajorVersionThis;
				gsMinorVersion = gsMinorVersionThis;
			}
		}

		//Did we find a version? And can we go into that subdir?
		if ((idGSVersionSubKey >= 0) && (gsReg.Open(SubKeys[idGSVersionSubKey])))
		{
			if (gsReg.Read(_T("GS_DLL"),m_strGhostscriptPath))
			{
				m_strGhostscriptPath = CPathTool::Cat(CPathTool::GetDirectory(m_strGhostscriptPath),_T("gswin64c.exe"));
				if (ff.FindFile(m_strGhostscriptPath))
				{
					m_bGhostscriptInstalled = true;
					m_bGhostscriptViaPS2PDF = false;
				}
				else
				{
					m_strGhostscriptPath = CPathTool::Cat(CPathTool::GetDirectory(m_strGhostscriptPath),_T("gswin32c.exe"));
					if (ff.FindFile(m_strGhostscriptPath))
					{
						m_bGhostscriptInstalled = true;
						m_bGhostscriptViaPS2PDF = false;
					}
				}

				ff.Close();
			}
		}

		gsReg.Close();
	}

	// Detect SumatraPDF
	ATL::CRegKey reg;

	// A per-user installation of SumatraPDF (its default) registers under HKCU
	if (reg.Open(HKEY_CURRENT_USER,_T("SOFTWARE\\Microsoft\\Windows\\CurrentVersion\\Uninstall\\SumatraPDF"), KEY_READ) == ERROR_SUCCESS
		|| reg.Open(HKEY_LOCAL_MACHINE,_T("SOFTWARE\\Microsoft\\Windows\\CurrentVersion\\Uninstall\\SumatraPDF"), KEY_READ) == ERROR_SUCCESS
		|| reg.Open(HKEY_LOCAL_MACHINE,_T("SOFTWARE\\Wow6432Node\\Microsoft\\Windows\\CurrentVersion\\Uninstall\\SumatraPDF"), KEY_READ) == ERROR_SUCCESS)
	{
		ULONG length = MAX_PATH;		

		if (reg.QueryStringValue(_T("InstallLocation"),sumatra_path_.GetBuffer(length),&length) == ERROR_SUCCESS)
		{
			sumatra_path_.ReleaseBuffer(length);
			sumatra_path_ = CPathTool::Cat(sumatra_path_,_T("SumatraPDF.exe"));

			if (CPathTool::Exists(sumatra_path_))
				sumatra_installed_ = true;
		}
		else
			sumatra_path_.ReleaseBuffer(0);

		reg.Close();
	}
	else
	{
		//Older versions of Sumatra wrote their installation directory here:	
		if (reg.Open(HKEY_LOCAL_MACHINE,_T("Software\\SumatraPDF"), KEY_READ) == ERROR_SUCCESS
			|| reg.Open(HKEY_LOCAL_MACHINE,_T("Software\\Wow6432Node\\SumatraPDF"), KEY_READ) == ERROR_SUCCESS)
		{
			ULONG length = MAX_PATH;		

			if (reg.QueryStringValue(_T("Install_Dir"),sumatra_path_.GetBuffer(length),&length) == ERROR_SUCCESS)
			{
				sumatra_path_.ReleaseBuffer(length);
				sumatra_path_ = CPathTool::Cat(sumatra_path_,_T("SumatraPDF.exe"));

				if (CPathTool::Exists(sumatra_path_))
					sumatra_installed_ = true;
			}
			else
				sumatra_path_.ReleaseBuffer(0);

			reg.Close();
		}
	}

	// No GhostScript found?
	if (!m_bGhostscriptInstalled)
	{
		// Look for p2pdf.exe in the MiKTeX bin directory
		const CString path = GetDistributionFilePath(_T("ps2pdf.exe"));

		if (CPathTool::Exists(path))
		{
			m_bGhostscriptInstalled = true;
			m_bGhostscriptViaPS2PDF = true;
			m_strGhostscriptPath = path;
		}
	}

	//Can the user create PDFs?
	if (!m_bPdfLatexInstalled && !m_bGhostscriptInstalled)
	{
		// There is no pdflatex or Ghostscript,
		// so we don't need a pdf-viewer.
		// Lets finish.
		ShowInformation();
	}
	else
	{
		// OK, the user can generate PDF-documents.
		// Lets look for an application to view them
		CString strViewer = FindApplicationForDocType(_T(".pdf"));

		m_wndPagePdfViewer.m_strPath = strViewer;

		//If Sumatra is installed, then we take it regardless of the registered app for PDFs
		//Sumatra is our preferred PDF viewer due to its forward/inverse search, speed, and license.
		// - make sure we have the right path; registered path is prefered
		if (!IsSumatraPDF(m_wndPagePdfViewer.m_strPath) && sumatra_installed_)
		{
			//This overwrites Adobe Reader, if its registered for PDFs, but SumatraPDF is installed, too.
			m_wndPagePdfViewer.m_strPath = sumatra_path_;
		}

		//If one of them is found, we are finished.
		if (IsAcrobat(strViewer) || IsSumatraPDF(strViewer))
		{
			// Standard viewer is Acrobat Reader or SumatraPDF
			ShowInformation();
			//The options will be configured later
			m_wndPagePdfViewer.m_strSingleInstanceOption.Empty();
			m_wndPagePdfViewer.m_strForwardSearchOption.Empty();
		}
		else
		{
			//Neither Adobe Reader nor SumatraPDF are installed
			//Let user make his configuration
			SetActivePage(pagePdfViewer);
		}
	}
}


void COutputWizard::ShowInformation()
{
	// generate list of output types to create
	m_wndPageFinish.m_strList.Empty();

#ifdef UNICODE
#pragma warning(push)
#pragma warning(disable: 4428) // universal-character-name encountered in source
	const CString prefix(_T("\u2022 "));
#pragma warning(pop)
#else
	const CString prefix(_T("- "));
#endif // UNICODE

	const CString newline(_T("\n"));

	if (m_bLatexInstalled)
		m_wndPageFinish.m_strList += prefix + GetProfileName(STE_OUTPUTWIZARD_DVITYPE) + newline;

	if (dvipdfm_installed_)
		m_wndPageFinish.m_strList += prefix + GetProfileName(STE_OUTPUTWIZARD_DVIPDFMTYPE) + newline;

	if (m_bDvipsInstalled && m_bLatexInstalled)
		m_wndPageFinish.m_strList += prefix + GetProfileName(STE_OUTPUTWIZARD_PSTYPE) + newline;

	if (m_bPdfLatexInstalled)
		m_wndPageFinish.m_strList += prefix + GetProfileName(STE_OUTPUTWIZARD_PDFTYPE) + newline;

	if (m_bGhostscriptInstalled)
		m_wndPageFinish.m_strList += prefix + GetProfileName(STE_OUTPUTWIZARD_PDFVIAPSTYPE) + newline;

	if (lualatexInstalled_)
		m_wndPageFinish.m_strList += prefix + GetProfileName(STE_OUTPUTWIZARD_PDFVIALUALATEX) + newline;

	if (xelatexInstalled_)
		m_wndPageFinish.m_strList += prefix + GetProfileName(STE_OUTPUTWIZARD_PDFVIAXELATEX) + newline;

	SetActivePage(pageFinish);
}

/// Called at the end of the wizard when the user clicks 'Finish'.
void COutputWizard::GenerateOutputProfiles()
{
	CString strError;

	// Some things, that we will reuse inside this function
	// - Options for normal latex
	CString strLatexOptions(_T("-interaction=nonstopmode "));
	strLatexOptions += defaultInputPlaceholder;

	// - Options for PDFLatex
	CString strPDFLatexOptions(_T("-interaction=nonstopmode "));
	strPDFLatexOptions += defaultInputPlaceholder;

	// - Only MiKTeX supports the -max-print-line=N feature
	if (distribution_ == MiKTeX)
	{
		// Put the options before the input file placeholder
		strLatexOptions = _T("-max-print-line=120 ") + strLatexOptions;
		strPDFLatexOptions = _T("-max-print-line=120 ") + strPDFLatexOptions;
	}

	const CString dviOptions(_T("-src ") + strLatexOptions); // Source links

	// Did the user select SumatraPDF?
	if (IsSumatraPDF(m_wndPagePdfViewer.GetViewerPath()))
	{
		strPDFLatexOptions = _T("-synctex=-1 ") + strPDFLatexOptions; // Use SyncTeX then
	}

	// LaTeX => DVI
	if (m_bLatexInstalled)
	{
		CString strProfile(GetProfileName(STE_OUTPUTWIZARD_DVITYPE));

		strError.Format(STE_OUTPUTWIZARD_OUTPUTTYPEEXISTS, (LPCTSTR)strProfile);
		BOOL bExists = m_profiles.Exists(strProfile);

		// create profile
		CProfile p;

		if (!bExists || AfxMessageBox(strError,MB_ICONQUESTION | MB_YESNO) == IDYES)
		{
			if (bExists)
				m_profiles.Remove(strProfile);			

			p.SetLatexPath(GetDistributionFilePath(_T("latex.exe")),dviOptions);
			SetupBibTeX(p);
			SetupMakeIndex(p);

			// add viewer settings
			if (!m_wndPageDviViewer.m_strPath.IsEmpty())
			{
				SetupYAP(p);
			}

			SetupPreviewDVI(p);

			// add profile to map
			m_profiles.Add(strProfile,p);
		}
		else {
			CProfile* pp;
			
			if (m_profiles.Lookup(strProfile,pp))
				p = *pp;
		}

		// DVI => PDF
		if (dvipdfm_installed_)
		{
			strProfile = GetProfileName(STE_OUTPUTWIZARD_DVIPDFMTYPE);

			strError.Format(STE_OUTPUTWIZARD_OUTPUTTYPEEXISTS, (LPCTSTR)strProfile);
			bExists = m_profiles.Exists(strProfile);
		
			if (!bExists || AfxMessageBox(strError,MB_ICONQUESTION | MB_YESNO) == IDYES)
			{

				if (bExists)
					m_profiles.Remove(strProfile);

				CPProcessor dvipdfm(_T("dvipdfm"), dvipdfm_path_,
					_T("\"%bm.dvi\""));
				p.GetPostProcessorArray().Add(dvipdfm);
				p.SetLaTeXArguments(strPDFLatexOptions); // Use PDF arguments

				AssignPDFViewer(p);
				SetupPreviewDVI(p);

				m_profiles.Add(strProfile,p);
			}
		}
	}

	// LaTeX => PS
	if (m_bLatexInstalled && m_bDvipsInstalled)
	{
		CString strProfile(GetProfileName(STE_OUTPUTWIZARD_PSTYPE));

		strError.Format(STE_OUTPUTWIZARD_OUTPUTTYPEEXISTS, (LPCTSTR)strProfile);
		BOOL bExists = m_profiles.Exists(strProfile);

		if (!bExists || AfxMessageBox(strError,MB_ICONQUESTION | MB_YESNO) == IDYES)
		{
			if (bExists)
				m_profiles.Remove(strProfile);

			// create profile
			CProfile p;

			p.SetLatexPath(
				GetDistributionFilePath(_T("latex.exe")),dviOptions);
			SetupBibTeX(p);
			SetupMakeIndex(p);
			SetupPreviewDVI(p);

			// add post processor dvips
			CPProcessor pp(
				_T("DviPs"),GetDistributionFilePath(_T("dvips.exe")),
				_T("\"%Bm.dvi\""));
			p.GetPostProcessorArray().Add(pp);

			// add viewer settings
			if (!m_wndPagePsViewer.m_strPath.IsEmpty())
			{
				p.SetViewerPath(m_wndPagePsViewer.m_strPath);

				CProcessCommand cmd;
				CProfile::CCommand profileCmd;
				profileCmd.SetActiveCommand(CProfile::CCommand::typeProcess);

				cmd.Set(
					m_wndPagePsViewer.m_strPath,
					m_wndPagePsViewer.m_strSingleInstanceOption + _T(" \"%bm.ps\""));
				profileCmd.SetProcessCommand(cmd);
				p.SetViewProjectCmd(profileCmd);

				cmd.Set(
					m_wndPagePsViewer.m_strPath,
					m_wndPagePsViewer.m_strSingleInstanceOption + _T(' ')
					+ m_wndPagePsViewer.m_strForwardSearchOption + _T(" \"%bm.ps\""));
				profileCmd.SetProcessCommand(cmd);
				p.SetViewCurrentCmd(profileCmd);
			}

			// add profile to map
			m_profiles.Add(strProfile,p);
		}
	}

	// LaTeX => PDF
	if (m_bPdfLatexInstalled)
		GeneratePDFProfile(GetProfileName(STE_OUTPUTWIZARD_PDFTYPE), strPDFLatexOptions,m_wndPagePdfViewer.m_strPath);


	// LaTeX => PS => PDF
	if (m_bLatexInstalled && m_bDvipsInstalled && m_bGhostscriptInstalled)
	{
		CString strProfile(GetProfileName(STE_OUTPUTWIZARD_PDFVIAPSTYPE));

		strError.Format(STE_OUTPUTWIZARD_OUTPUTTYPEEXISTS, (LPCTSTR)strProfile);
		BOOL bExists = m_profiles.Exists(strProfile);

		if (!bExists || AfxMessageBox(strError,MB_ICONQUESTION | MB_YESNO) == IDYES)
		{
			if (bExists)
				m_profiles.Remove(strProfile);

			// create profile
			CProfile p;

			p.SetLatexPath(GetDistributionFilePath(
										  _T("latex.exe")),strLatexOptions);
			SetupBibTeX(p);
			SetupMakeIndex(p);
			SetupPreviewDVI(p);

			// add post processor dvips
			CPProcessor ppDVIPS(
				_T("DviPs (PDF)"),GetDistributionFilePath(_T("dvips.exe")),
				_T("-P pdf \"%Bm.dvi\""));
			p.GetPostProcessorArray().Add(ppDVIPS);

			// add post processor Ghostscript or ps2pdf
			if (m_bGhostscriptViaPS2PDF)
			{
				//ps2pdf
				CPProcessor ppPS2PDF(
					_T("ps2pdf"), m_strGhostscriptPath,
					_T("\"%bm.ps\""));
				p.GetPostProcessorArray().Add(ppPS2PDF);
			}
			else
			{
				//Ghostscript directly
				CPProcessor ppGS(
					_T("Ghostscript (ps2pdf)"),m_strGhostscriptPath,
					_T("-sPAPERSIZE=a4 -dSAFER -dBATCH -dNOPAUSE -sDEVICE=pdfwrite -sOutputFile=\"%bm.pdf\" -c save pop -f \"%bm.ps\""));
				p.GetPostProcessorArray().Add(ppGS);
			}

			p.SetLaTeXArguments(strPDFLatexOptions); // Use PDF arguments
			AssignPDFViewer(p);

			// add profile to map
			m_profiles.Add(strProfile,p);
		}
	}

	// LuaLaTeX => PDF
	if (lualatexInstalled_) {
		GeneratePDFProfile(GetProfileName(STE_OUTPUTWIZARD_PDFVIALUALATEX),
			strPDFLatexOptions,m_wndPagePdfViewer.GetViewerPath(), LuaLaTeXFileName);
	}

	// XeLaTeX => PDF
	if (xelatexInstalled_) {
		GeneratePDFProfile(GetProfileName(STE_OUTPUTWIZARD_PDFVIAXELATEX),
			strPDFLatexOptions,m_wndPagePdfViewer.GetViewerPath(), XeLaTeXFileName);
	}
}

void COutputWizard::BuildPropPageArray()
{
	CPropertySheet::BuildPropPageArray();
	FixPropSheetFont(m_psh,m_pages);
}

void COutputWizard::AssignPDFViewer( CProfile &p, const CString& path )
{
	// add viewer settings
	if (!path.IsEmpty())
	{
		p.SetViewerPath(path);

		const CString file = CPathTool::GetFile(path);

		if (IsAcrobat(file))
		{
			// Acrobat reader specific commands
			SetupAcrobatDDE(p);
		}
		else if (IsSumatraPDF(file))
		{
			// SumatraPDF specific commands
			SetupSumatraDDE(p);
		}
		else
		{
			SetupGenericPDF(p);
		}
	}
}

void COutputWizard::AssignPDFViewer(CProfile& p)
{
	AssignPDFViewer(p,m_wndPagePdfViewer.m_strPath);
}

void COutputWizard::SetupSumatraDDE( CProfile &p )
{
	CString app;
	app.ReleaseBuffer(::GetModuleFileName(0,app.GetBuffer(MAX_PATH),MAX_PATH));

	CString exec = m_wndPagePdfViewer.m_strPath;
	exec += _T(" -inverse-search \"\\\"") + app + _T("\\\" /ddecmd \\\"[goto('%f','%l')]\\\"\"");

	p.SetViewerPath(exec);

	CProfile::CCommand ViewOutputCmd;
	ViewOutputCmd.SetActiveCommand(CProfile::CCommand::typeProcess);
	CProcessCommand SumatraProcessCmd;
	SumatraProcessCmd.Set(m_wndPagePdfViewer.m_strPath, _T("\"%bm.pdf\""));
	ViewOutputCmd.SetProcessCommand(SumatraProcessCmd);
	p.SetViewProjectCmd(ViewOutputCmd);

	CDdeCommand SumatraDDECmd;
	CProfile::CCommand ForwardSearchCmd;
	ForwardSearchCmd.SetActiveCommand(CProfile::CCommand::typeDde);

	SumatraDDECmd.SetExecutable(m_wndPagePdfViewer.m_strPath);
	SumatraDDECmd.SetCommand(_T("[ForwardSearch(\"%bm.pdf\",\"%Wc\",%l,0,0,1)]"));

	SumatraDDECmd.SetServer(_T("sumatra"),_T("control"));
	ForwardSearchCmd.SetDdeCommand(SumatraDDECmd);

	p.SetViewCurrentCmd(ForwardSearchCmd);

	p.SetViewCloseCmd(CProfile::CCommand());
	p.SetCloseView(false);
}

void COutputWizard::SetupAcrobatDDE( CProfile &p )
{
	// Acrobat reader specific commands
	CDdeCommand cmd;
	CProfile::CCommand profileCmd;
	profileCmd.SetActiveCommand(CProfile::CCommand::typeDde);

	//Get the version of the targeted Adobe Reader/Acrobat
	// in order to properly setup the DDE server name
	// (only for versions >= 10; older versions just use "acroview")
	CString DDEServerName(_T("acroview"));
	const tregex regexReaderVersion(_T(".*\\\\Reader ([\\d]+)\\..*"));
	const tregex regexAcrobatVersion(_T(".*\\\\Acrobat ([\\d]+)\\..*"));
	std::match_results<LPCTSTR> what;
	LPCTSTR lpStart = m_wndPagePdfViewer.m_strPath;
	LPCTSTR lpEnd = lpStart + m_wndPagePdfViewer.m_strPath.GetLength();
	if (regex_search(lpStart, lpEnd, what, regexReaderVersion))
	{
		CString VersionNumberString(what[1].first, what[1].second - what[1].first);
		if (_wtoi(VersionNumberString) >= 10)
		{
			DDEServerName = CString(_T("acroview")) + _T("R") + VersionNumberString;
		}
	}
	else if (regex_search(lpStart, lpEnd, what, regexAcrobatVersion))
	{
		CString VersionNumberString(what[1].first, what[1].second - what[1].first);
		if (_wtoi(VersionNumberString) >= 10)
		{
			DDEServerName = CString(_T("acroview")) + _T("A") + VersionNumberString;
		}
	}

	cmd.SetExecutable(m_wndPagePdfViewer.m_strPath);
	cmd.SetCommand(_T("[DocOpen(\"%bm.pdf\")][FileOpen(\"%bm.pdf\")]"));
	cmd.SetServer(DDEServerName, _T("control"));
	profileCmd.SetDdeCommand(cmd);
	p.SetViewProjectCmd(profileCmd);

	p.SetViewCurrentCmd(profileCmd);

	cmd.SetCommand(_T("[DocClose(\"%bm.pdf\")]"));
	profileCmd.SetDdeCommand(cmd);
	p.SetViewCloseCmd(profileCmd);
	p.SetCloseView(true);
}

void COutputWizard::SetupYAP( CProfile &p )
{
	p.SetViewerPath(m_wndPageDviViewer.m_strPath);

	CProcessCommand cmd;
	CProfile::CCommand profileCmd;
	profileCmd.SetActiveCommand(CProfile::CCommand::typeProcess);

	cmd.Set(
		m_wndPageDviViewer.m_strPath,
		m_wndPageDviViewer.m_strSingleInstanceOption + _T(" \"%bm.dvi\""));
	profileCmd.SetProcessCommand(cmd);
	p.SetViewProjectCmd(profileCmd);

	cmd.Set(
		m_wndPageDviViewer.m_strPath,
		m_wndPageDviViewer.m_strSingleInstanceOption + _T(' ')
		+ m_wndPageDviViewer.m_strForwardSearchOption + _T(" \"%bm.dvi\""));
	profileCmd.SetProcessCommand(cmd);
	p.SetViewCurrentCmd(profileCmd);
}

void COutputWizard::SetupGenericPDF( CProfile &p )
{
	// general commands
	CProcessCommand cmd;
	CProfile::CCommand profileCmd;
	profileCmd.SetActiveCommand(CProfile::CCommand::typeProcess);

	cmd.Set(
		m_wndPagePdfViewer.m_strPath,
		m_wndPagePdfViewer.m_strSingleInstanceOption + _T(" \"%bm.pdf\""));
	profileCmd.SetProcessCommand(cmd);
	p.SetViewProjectCmd(profileCmd);

	cmd.Set(
		m_wndPagePdfViewer.m_strPath,
		m_wndPagePdfViewer.m_strSingleInstanceOption + _T(' ')
		+ m_wndPagePdfViewer.m_strForwardSearchOption + _T(" \"%bm.pdf\""));
	profileCmd.SetProcessCommand(cmd);
	p.SetViewCurrentCmd(profileCmd);
}

void COutputWizard::GeneratePDFProfile( const CString& name, const CString& strPDFLatexOptions, const CString& viewer_path, const CString& latexFileName )
{
	CString strError;
	strError.Format(STE_OUTPUTWIZARD_OUTPUTTYPEEXISTS, (LPCTSTR)name);
	BOOL bExists = m_profiles.Exists(name);

	if (!bExists || AfxMessageBox(strError,MB_ICONQUESTION | MB_YESNO) == IDYES)
	{
		if (bExists)
			m_profiles.Remove(name);

		// create profile
		CProfile p;

		p.SetLatexPath(GetDistributionFilePath(latexFileName),strPDFLatexOptions);
		SetupBibTeX(p);
		SetupMakeIndex(p);
		SetupPreviewPDF(p);

		// add viewer settings
		AssignPDFViewer(p,viewer_path);

		// add profile to map
		m_profiles.Add(name,p);
	}
}

void COutputWizard::GeneratePDFProfile( const CString& name, const CString& strPDFLatexOptions, const CString& viewer_path )
{
	GeneratePDFProfile(name, strPDFLatexOptions, viewer_path, _T("pdflatex.exe"));
}

const CString COutputWizard::FindMiKTeXInstallLocation()
{
	typedef std::vector<CString> StringVector;
	
	StringVector paths;
	paths.reserve(10);

	LPCTSTR const mikbin = _T("miktex\\bin");
	LPCTSTR const mikbin64 = _T("miktex\\bin\\x64");

	ATL::CRegKey reg;

	// Known (future) MiKTeX versions - prefering newer ones
	const CString versions[] = {
		_T("MiKTeX"),
		_T("MiKTeX 2.9"),
		_T("MiKTeX 2.8"),
		_T("MiKTeX 2.7")
	};

	// Possible locations in the registry - as of today (27th December 2026), a 64 Bit mikTeX 2.9 writes its uninstall info into the first path
	const CString registrylocations[] = {
		_T("Software\\Microsoft\\Windows\\CurrentVersion\\Uninstall\\"),
		_T("Software\\Wow6432Node\\Microsoft\\Windows\\CurrentVersion\\Uninstall\\")
	};

	//Possible roots. User settings are prefered.
	const HKEY registryroots[] = {HKEY_CURRENT_USER, HKEY_LOCAL_MACHINE};

	const int NumVersions = sizeof(versions) / sizeof(*versions);
	const int NumRegLoc = sizeof(registrylocations) / sizeof(*registrylocations);
	const int NumRegRoots = sizeof(registryroots) / sizeof(*registryroots);

	for (int i = 0; i < NumVersions; i++)
	{
		for(int j = 0; j < NumRegLoc; j++)
		{
			for(int k = 0; k < NumRegRoots; k++)
			{
				const CString key = registrylocations[j] + versions[i];

				if (reg.Open(registryroots[k], key, KEY_READ) == ERROR_SUCCESS)
				{
					TCHAR path[MAX_PATH];
					ULONG length = MAX_PATH;

					if (reg.QueryStringValue(_T("InstallLocation"),path,&length) == ERROR_SUCCESS)
					{
						path[length] = 0;
						paths.push_back(CPathTool::Cat(path, mikbin64)); //We prefer a 64 Bit version, if available
						paths.push_back(CPathTool::Cat(path, mikbin));
					}

					reg.Close();
				}
			}
		}
	}

	//miktex 2.6 - User
	paths.push_back(CPathTool::Cat(ReadStringFromRegistry(false,_T("SOFTWARE\\MiKTeX.org\\MiKTeX\\2.6\\Core"),_T("Install")),mikbin));
	//miktex 2.6 - Admin
	paths.push_back(CPathTool::Cat(ReadStringFromRegistry(true,_T("SOFTWARE\\MiKTeX.org\\MiKTeX\\2.6\\Core"),_T("Install")),mikbin));
	//miktex 2.5 - User
	paths.push_back(CPathTool::Cat(ReadStringFromRegistry(false,_T("SOFTWARE\\MiKTeX.org\\MiKTeX\\2.5\\Core"),_T("Install")),mikbin));
	//miktex 2.5 - Admin
	paths.push_back(CPathTool::Cat(ReadStringFromRegistry(true,_T("SOFTWARE\\MiKTeX.org\\MiKTeX\\2.5\\Core"),_T("Install")),mikbin));
	//miktex 2.4 - User
	paths.push_back(CPathTool::Cat(ReadStringFromRegistry(false,_T("SOFTWARE\\MiK\\MiKTeX\\CurrentVersion\\MiKTeX"),_T("Install Root")),mikbin));
	//miktex 2.4 - Admin
	paths.push_back(CPathTool::Cat(ReadStringFromRegistry(true,_T("SOFTWARE\\MiK\\MiKTeX\\CurrentVersion\\MiKTeX"),_T("Install Root")),mikbin));

	CString strPath;

	for (StringVector::const_iterator it = paths.begin(); it != paths.end() && strPath.IsEmpty(); ++it)
	{
		if (CPathTool::Exists(CPathTool::Cat(*it,_T("latex.exe"))))
			strPath = *it;
	}

	if (!strPath.IsEmpty())
		distribution_name_ = _T("MiKTeX");

	return strPath;
}

const CString COutputWizard::FindTeXLiveInstallLocation()
{
	//Searching for registered viewers / editors of TeXLive
	std::array<CString, 7> Years = {_T("2030"), _T("2029"), _T("2028"), _T("2027"), _T("2026"), _T("2025"), _T("2024")};
	std::array<CString, 3> Progs = {_T("TL.DVIOUT.view."), _T("TL.PSViewer.view."), _T("TL.TeXworks.edit.")};

	ATL::CRegKey reg;
	for (const auto& Year : Years)
	{
		for (const auto& Prog : Progs)
		{
			//HKEY_CURRENT_USER\Software\Classes\TL.DVIOUT.view.2026\shell\open\command
			const CString key = CString(_T("Software\\Classes\\")) + Prog + Year + CString(_T("\\shell\\open\\command"));

			//A per-user installation registers under HKCU, an installation for all users under HKLM.
			if (reg.Open(HKEY_CURRENT_USER, key, KEY_READ) == ERROR_SUCCESS
				|| reg.Open(HKEY_LOCAL_MACHINE, key, KEY_READ) == ERROR_SUCCESS)
			{
				CString strPath;
				ULONG length = MAX_PATH;

				if (reg.QueryStringValue(_T(""), strPath.GetBuffer(length), &length) == ERROR_SUCCESS) //"" means (Default) value
				{
					strPath.ReleaseBuffer(length);

					//"C:\Work\texlive\2026\bin\windows\dviout.exe" "%1"
					const int index = strPath.ReverseFind(_T('\\'));
					if (index != -1)
					{
						strPath.Delete(index,strPath.GetLength() - index);
						strPath.Trim(_T('"')); // Remove the leading and trailing "
						if (CPathTool::Exists(CPathTool::Cat(strPath, _T("latex.exe"))))
						{
							reg.Close();
							distribution_name_ = CString(_T("TeX Live ")) + Year;
							return strPath;
						}
					}
				}

				reg.Close();
			}
		}
	}

	return CString();
}

const CString& COutputWizard::GetDistributionName() const
{
	return distribution_name_;
}

const CString COutputWizard::GetDistributionFilePath( LPCTSTR fileName ) const
{
	return CPathTool::Cat(m_wndPageDistributionPath.m_strPath, fileName);
}

bool COutputWizard::IsCompilerAvailable(LPCTSTR fileName) const
{
	const CString path = GetDistributionFilePath(fileName);
	bool result;

	if (CPathTool::Exists(path)) {
		result = true;
	}
	else
		result = false;

	return result;
}

void COutputWizard::SetupBibTeX(CProfile &p)
{
	p.SetBibTexPath(GetDistributionFilePath(_T("bibtex.exe")),
		_T("\"%tm\""));
}

void COutputWizard::SetupMakeIndex(CProfile &p)
{
	p.SetMakeIndexPath(GetDistributionFilePath(_T("makeindex.exe")),
		_T("\"%tm.idx\" -t \"%tm.ilg\" -o \"%tm.ind\""));
}

void COutputWizard::SetupPreviewDVI(CProfile& p)
{
	p.SetPreviewImagePath(_T("%dm\\txcpreview\\preview.png"));

	CPProcessorArray& PreviewProcs = p.GetPreviewProcessorArray();
	PreviewProcs.RemoveAll();

	CPProcessor CopyA = CPProcessor(_T("Copy aux file"),
								   _T("cmd.exe"),
								   _T("/c \"copy /y ..\\%tm.aux preview.aux\""));

	CPProcessor LaTeX = CPProcessor(_T("LaTeX"),
								   GetDistributionFilePath(_T("latex.exe")),
								   _T("-jobname=preview -include-directory=.. -shell-escape -interaction=nonstopmode \"%wp\""));

	CPProcessor DVIPN = CPProcessor(_T("dvipng"),
								   GetDistributionFilePath(_T("dvipng.exe")),
								   _T("-D %DPI -o preview.png preview.dvi"));
	
	PreviewProcs.Add(CopyA);
	PreviewProcs.Add(LaTeX);
	PreviewProcs.Add(DVIPN);
}

void COutputWizard::SetupPreviewPDF(CProfile& p)
{
	p.SetPreviewImagePath(_T("%dm\\txcpreview\\preview.png"));

	CPProcessorArray& PreviewProcs = p.GetPreviewProcessorArray();
	PreviewProcs.RemoveAll();

	CPProcessor CopyA = CPProcessor(_T("Copy aux file"),
								 _T("cmd.exe"),
								 _T("/c \"copy /y ..\\%tm.aux preview.aux\""));

	CPProcessor LaTeX = CPProcessor(_T("LaTeX"),
								 GetDistributionFilePath(_T("pdflatex.exe")),
								 _T("-jobname=preview -include-directory=.. -shell-escape -interaction=nonstopmode \"%wp\""));

	CPProcessor PDFCR = CPProcessor(_T("pdfcrop"),
								 GetDistributionFilePath(_T("pdfcrop.exe")),
								 _T("--verbose --hires preview.pdf"));

	CPProcessor CAIRO = CPProcessor(_T("pdftocairo"),
								 GetDistributionFilePath(_T("pdftocairo.exe")),
								 _T("-png -singlefile -r %DPI preview-crop.pdf preview"));

	PreviewProcs.Add(CopyA);
	PreviewProcs.Add(LaTeX);
	PreviewProcs.Add(PDFCR);
	PreviewProcs.Add(CAIRO);
}
