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

#include <sstream>
#include <functional>

#include "resource.h"
#include "Profile.h"
#include "MainFrm.h"
#include "LatexProject.h"
#include "Configuration.h"
#include "global.h"
#include "ProjectPropertyDialog.h"
#include "Process.h"
#include "TextSourceFile.h"
#include "ItemPropertyDialog.h"
#include "ChildFrm.h"
#include "OutputDoc.h"
#include "ProjectNewDialog.h"
#include "Speller.h"
#include "SpellCheckDlg.h"
#include "LaTeXDocument.h"
#include "DocumentBookmarks.h"
#include "TeXnicCenter.h"

IMPLEMENT_DYNCREATE(CLaTeXProject,CProject)

BEGIN_INTERFACE_MAP(CLaTeXProject,CProject)
INTERFACE_PART(CLaTeXProject,Interfaces::IID_IProject,Project)
END_INTERFACE_MAP()

CLaTeXProject::CLaTeXProject()
		: m_bCanParse(TRUE),
		LastParseResult(ParseResult::None),
		bReparseRequested(false),
		m_bCanRunLatex(TRUE),
		m_pStructureParser(NULL),
		m_bUseBibTex(FALSE),
		m_bUseMakeIndex(FALSE),
		m_nInitialNavigatorTab(0),
		tabbed_pane_(0)
{
	// initialization
	m_strProjectLanguage = CConfiguration::GetInstance()->m_strLanguageDefault;
	m_strProjectDialect = CConfiguration::GetInstance()->m_strLanguageDialectDefault;

	// Initialize the control bars and main frame pointer members
	m_pwndMainFrame = static_cast<CMainFrame*>(AfxGetMainWnd());
	ASSERT(m_pwndMainFrame);

	m_pStructureParser = new CStructureParser(this,m_pwndMainFrame->GetOutputDoc() /*, this */);
	ASSERT(m_pStructureParser);

	if (!m_pStructureParser)
		AfxThrowMemoryException();
}

CLaTeXProject::~CLaTeXProject()
{
	delete m_pStructureParser;
}

BOOL CLaTeXProject::OnNewProject()
{
	if (!CProject::OnNewProject())
		return FALSE;

	//Add views to the docking bars in the frame wnd
	m_nInitialNavigatorTab = 0;
	CreateProjectViews();

	CProjectNewDialog dlg;

	dlg.AddTemplateFilter(_T("*.tex"),RUNTIME_CLASS(CFileBasedProjectTemplateItem));
	dlg.AddTemplateFilter(_T("*.dll"),RUNTIME_CLASS(CWizardBasedProjectTemplateItem));

	for (int i = 0; i < CConfiguration::GetInstance()->m_astrProjectTemplatePaths.GetSize(); i++)
		dlg.AddSearchDir(CConfiguration::GetInstance()->m_astrProjectTemplatePaths[i]);

	if (dlg.DoModal() == IDCANCEL)
		return FALSE;

	//Save and add to LRU
	DoFileSave();
	theApp.m_recentProjectList.Add(GetPathName());
	theApp.UpdateJumpList();
	if (m_pwndMainFrame) m_pwndMainFrame->UpdateFrameTitle();

	//Trigger analysis - parse project
	m_pwndMainFrame->PostMessage(WM_COMMAND,ID_PROJECT_PARSE);

	return TRUE;
}

BOOL CLaTeXProject::OnNewProjectFromDoc(LPCTSTR lpszDocPathName)
{
	if (!CProject::OnNewProjectFromDoc(lpszDocPathName))
		return false;

	if (!CPathTool::Exists(lpszDocPathName))
	{
		AfxMessageBox(STE_PROJECT_MAINFILENOTFOUND,MB_ICONSTOP | MB_OK);
		return false;
	}

	//Set the path of the project file
	CString ProjectFileName = GetProjectFileNameFromDoc(lpszDocPathName);
	if (ProjectFileName.IsEmpty()) return false;

	//Does it already exist?
	if (CheckExistingProjectFile(ProjectFileName))
	{
		// save modified documents
		if (!theApp.SaveAllModified()) return false;

		// close latex-documents
		// skipping annoying question in this version --
		// just closing the documents.
		// lets see, what the users will say ...
		theApp.CloseAllDocuments(theApp.m_bEndSession);

		//Open the project
		OnOpenProject(ProjectFileName);
		//... and (at least) the main file
		OnProjectOpenMainfile();

		return true;
	}

	//Set it
	SetPathName(ProjectFileName);

	//Set the main latex file
	SetMainPath(lpszDocPathName);

	//Open the properties dialog for the user to change some values.
	OnProjectProperties();

	//Save and add to LRU
	//DoFileSave(); ==> This brings up the Save-Dialog, if tcp is not there - not wanted
	OnSaveProject(GetPathName());
	theApp.m_recentProjectList.Add(GetPathName());
	theApp.UpdateJumpList();

	//Add views to the docking bars in the frame wnd
	m_nInitialNavigatorTab = 0;
	CreateProjectViews();

	//Open the main file (just to be sure)
	OnProjectOpenMainfile();

	//Trigger analysis - parse project
	m_pwndMainFrame->PostMessage(WM_COMMAND,ID_PROJECT_PARSE);

	return true;
}

CString CLaTeXProject::GetProjectFileNameFromDoc(LPCTSTR lpszDocPathName)
{
	CString ProjectFileName = (CPathTool::GetFileExtension(lpszDocPathName) == _T("tex"))
	                          ?
	                          CPathTool::GetBase(lpszDocPathName) + _T(".tcp")
	                          :
	                          _T("");
	return ProjectFileName;
};

bool CLaTeXProject::CheckExistingProjectFile(LPCTSTR lpszPathName)
{
	if (!CPathTool::Exists(lpszPathName)) return false;

	//Ask the user what to do
	CString strMsg;
	strMsg.Format(STE_PROJECT_EXISTS,lpszPathName);
	return (AfxMessageBox(strMsg,MB_ICONQUESTION | MB_YESNO) == IDYES);
};

LPCTSTR const TC_PROJECT_SESSION_EXT	= _T("tps");

BOOL CLaTeXProject::OnOpenProject(LPCTSTR lpszPathName)
{
	//+++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++
	// load project information
	CIniFile file(lpszPathName);

	if (!file.ReadFile())
		return FALSE;

	//Check if ini file contains any useful data.
	if (file.GetNumKeys() < 2)
	{
		//tcp-file not valid: inform the user about this error.
		CString strMsg;
		strMsg.Format(STE_FILE_INUSE,
		              (LPCTSTR)AfxLoadString(IDS_OPEN),
		              lpszPathName,
		              (LPCTSTR)AfxLoadString(STE_TCP_INVALID));

		AfxMessageBox(strMsg,MB_ICONEXCLAMATION | MB_OK);

		//and return without loading
		return false;
	}

	//Set the working dir of the project
	SetProjectDirectory(CPathTool::GetDirectory(lpszPathName));
	//Modify the LastOpenedFolder-Value to be the working dir
	AfxSetLastDirectory(CPathTool::GetDirectory(lpszPathName));

	//Load the Project Information
	Serialize(file,FALSE);

	//Initialize new speller and open ignored words
	if (theApp.NewSpeller(m_strProjectLanguage, m_strProjectDialect))
	{
		const CString sIgnoredPath = GetIgnoredWordsFileName();

		if (CPathTool::Exists(sIgnoredPath))
		{
			Speller* s = theApp.GetSpeller();
			if (s) s->LoadIgnoredWords(sIgnoredPath);
		}
	}

	SetModifiedFlag(FALSE);

	//+++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++
	// load project session
	CIniFile session(GetSessionPathName(lpszPathName));

	if (session.ReadFile())
		SerializeSession(session,FALSE);

	//+++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++
	// add views to the docking bars in the frame wnd
	CreateProjectViews();

	//+++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++
	// Activate Editor window
	if (m_pwndMainFrame)
	{
		m_pwndMainFrame->SendMessage(WM_COMMAND,ID_WINDOW_EDITOR);
		m_pwndMainFrame->PostMessage(WM_COMMAND,ID_PROJECT_PARSE);
		m_pwndMainFrame->UpdateFrameTitle();
	}

	return TRUE;
}

BOOL CLaTeXProject::OnSaveProject(LPCTSTR lpszPathName)
{
	//return CProject::OnSaveDocument(lpszPathName);
	CIniFile file(lpszPathName);
	file.Reset();
	if (!Serialize(file,TRUE))
		return FALSE;

	file.WriteFile();
	SetModifiedFlag(FALSE);
	return TRUE;
}

BOOL CLaTeXProject::SaveModified()
{
	if (!CProject::SaveModified())
		return FALSE;

	if (!theApp.GetLatexDocTemplate()->SaveAllModified())
		return FALSE;

	return TRUE;
}

void CLaTeXProject::OnClosing()
{
	// Save ignored words
	if (Speller* s = theApp.GetSpeller())
	{
		if (s->IsIgnoredModified())
		{
			const CString sIgnoredPath = GetIgnoredWordsFileName();
			s->SaveIgnoredWords(sIgnoredPath);
		}
		//Reset ignores?
	}

	//+++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++
	// store project session
	CString SessionPathName = GetSessionPathName();

	if (!SessionPathName.IsEmpty())
	{
		POSITION pos1 = theApp.GetFirstDocTemplatePosition();

		while (pos1) {
			CDocTemplate* t = theApp.GetNextDocTemplate(pos1);
			POSITION pos = t->GetFirstDocPosition();
			
			while (pos) {
				CDocument* doc = t->GetNextDoc(pos);
				ASSERT(doc->IsKindOf(RUNTIME_CLASS(CodeDocument)));
				SetFoldingPoints(doc->GetPathName(),static_cast<CodeDocument*>(doc)->GetContractedFoldingPoints());
				// Unsaved documents are closed without saving after the session is written
				static_cast<CodeDocument*>(doc)->GetDocumentBookmarks().KeepUnsavedPositions();
			}
		}

		CIniFile session(SessionPathName);
		session.Reset();
		SerializeSession(session,TRUE);
		session.WriteFile();
	}

	//+++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++
	// close latex-documents?

	// skipping annoying question in this version --
	// just closing the documents.
	// lets see, what the users will say ...
	theApp.CloseAllDocuments(theApp.m_bEndSession);

	//+++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++
	// remember last project
	if (theApp.m_bEndSession)
		CConfiguration::GetInstance()->m_strLastProject = GetPathName();
	else
		CConfiguration::GetInstance()->m_strLastProject.Empty();

	//+++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++
	// Clean up

	// cancel structure parsing
	if (m_pStructureParser)
	{
		m_pStructureParser->CancelParsing();
		WaitForSingleObject(m_pStructureParser->m_evtParsingDone,INFINITE);
	}

	// delete views
	DeleteProjectViews();

	CProject::OnClosing();
}

BEGIN_MESSAGE_MAP(CLaTeXProject,CProject)
	//{{AFX_MSG_MAP(CLaTeXProject)
	ON_COMMAND(ID_PROJECT_PROPERTIES,OnProjectProperties)
	ON_COMMAND(ID_PROJECT_OPEN_MAINFILE,OnProjectOpenMainfile)
	ON_COMMAND(ID_PROJECT_PARSED,OnProjectParsed)
	ON_COMMAND(ID_PROJECT_PARSE,OnProjectParse)
	ON_COMMAND(ID_ITEM_PROPERTIES,OnItemProperties)
	ON_UPDATE_COMMAND_UI(ID_ITEM_PROPERTIES,OnUpdateItemCmd)
	ON_COMMAND(ID_ITEM_GOTO,OnItemGoto)
	ON_COMMAND(ID_ITEM_INSERT_PAGEREF,OnItemInsertPageref)
	ON_COMMAND(ID_ITEM_INSERT_REF,OnItemInsertRef)
	ON_COMMAND(ID_ITEM_INSERT_LABEL,OnItemInsertLabel)
	ON_UPDATE_COMMAND_UI(ID_ITEM_GOTO,OnUpdateItemCmd)
	ON_UPDATE_COMMAND_UI(ID_ITEM_INSERT_PAGEREF,OnUpdateItemCmd)
	ON_UPDATE_COMMAND_UI(ID_ITEM_INSERT_REF,OnUpdateItemCmd)
	ON_UPDATE_COMMAND_UI(ID_ITEM_INSERT_LABEL,OnUpdateItemCmd)
	ON_COMMAND(ID_SPELL_PROJECT,OnSpellProject)
	//}}AFX_MSG_MAP
END_MESSAGE_MAP()


#ifdef _DEBUG
void CLaTeXProject::AssertValid() const
{
	CProject::AssertValid();
}

void CLaTeXProject::Dump(CDumpContext& dc) const
{
	CProject::Dump(dc);
}
#endif //_DEBUG


#define KEY_FORMATINFO						_T("FormatInfo")
#define VAL_FORMATINFO_TYPE					_T("Type")
#define VAL_FORMATINFO_VERSION				_T("Version")

#define KEY_PROJECTINFO						_T("ProjectInfo")
#define VAL_PROJECTINFO_WORKINGDIR			_T("WorkingDir")
#define VAL_PROJECTINFO_MAINFILE			_T("MainFile")
#define VAL_PROJECTINFO_USEBIBTEX			_T("UseBibTeX")
#define VAL_PROJECTINFO_USEMAKEINDEX		_T("UseMakeIndex")
#define VAL_PROJECTINFO_ACTIVEPROFILE		_T("ActiveProfile")

#define VAL_PROJECTINFO_PLANGUAGE			_T("ProjectLanguage")
#define VAL_PROJECTINFO_PDIALECT			_T("ProjectDialect")

#define CURRENTFORMATVERSION				4
#define	FORMATTYPE							_T("TeXnicCenterProjectInformation")

BOOL CLaTeXProject::Serialize(CIniFile &ini, BOOL bWrite)
{
	if (bWrite)
	{
		// setting format information
		ini.SetValue(KEY_FORMATINFO,VAL_FORMATINFO_TYPE,FORMATTYPE);
		ini.SetValue(KEY_FORMATINFO,VAL_FORMATINFO_VERSION,CURRENTFORMATVERSION);

		// setting project information
		ini.SetValue(KEY_PROJECTINFO,VAL_PROJECTINFO_MAINFILE,CPathTool::GetRelativePath(GetDirectory(),m_strMainPath));
		ini.SetValue(KEY_PROJECTINFO,VAL_PROJECTINFO_USEBIBTEX,(int)m_bUseBibTex);
		ini.SetValue(KEY_PROJECTINFO,VAL_PROJECTINFO_USEMAKEINDEX,(int)m_bUseMakeIndex);
		ini.SetValue(KEY_PROJECTINFO,VAL_PROJECTINFO_ACTIVEPROFILE,CProfileMap::GetInstance()->GetActiveProfileKey());

		ini.SetValue(KEY_PROJECTINFO,VAL_PROJECTINFO_PLANGUAGE,m_strProjectLanguage);
		ini.SetValue(KEY_PROJECTINFO,VAL_PROJECTINFO_PDIALECT,m_strProjectDialect);


		return TRUE;
	}
	else
	{
		// getting format information
		CString strType = ini.GetValue(KEY_FORMATINFO,VAL_FORMATINFO_TYPE,_T(""));
		int nVersion = ini.GetValue(KEY_FORMATINFO,VAL_FORMATINFO_VERSION,0);

		if (strType != FORMATTYPE)
			return FALSE;

		// setting project information
		if (!ini.VerifyValue(KEY_PROJECTINFO,VAL_PROJECTINFO_MAINFILE))
			return FALSE;

		if (nVersion == 1)
			m_strProjectDir = ini.GetValue(KEY_PROJECTINFO,VAL_PROJECTINFO_WORKINGDIR,_T(""));

		m_strMainPath = ini.GetValue(KEY_PROJECTINFO,VAL_PROJECTINFO_MAINFILE,_T(""));
		if (nVersion > 1)
			m_strMainPath = CPathTool::Cat(GetDirectory(),m_strMainPath);

		m_bUseBibTex = ini.GetValue(KEY_PROJECTINFO,VAL_PROJECTINFO_USEBIBTEX,FALSE);
		m_bUseMakeIndex = ini.GetValue(KEY_PROJECTINFO,VAL_PROJECTINFO_USEMAKEINDEX,FALSE);

		m_strProjectLanguage = ini.GetValue(KEY_PROJECTINFO,VAL_PROJECTINFO_PLANGUAGE,CConfiguration::GetInstance()->m_strLanguageDefault);
		if (m_strProjectLanguage.IsEmpty())
			m_strProjectLanguage = CConfiguration::GetInstance()->m_strLanguageDefault;
		m_strProjectDialect = ini.GetValue(KEY_PROJECTINFO,VAL_PROJECTINFO_PDIALECT,CConfiguration::GetInstance()->m_strLanguageDialectDefault);
		if (m_strProjectDialect.IsEmpty())
			m_strProjectDialect = CConfiguration::GetInstance()->m_strLanguageDialectDefault;

		if (nVersion > 2)
		{
			if (CProfileMap::GetInstance()->SetActiveProfile(ini.GetValue(KEY_PROJECTINFO,VAL_PROJECTINFO_ACTIVEPROFILE,_T("")), false, true))
			{
				//Successfull change of the active profile - update UI
				theApp.UpdateLaTeXProfileSel();
			}
			else
			{
				//Saved profile name not found - other profile used - set project to be modified
				SetModifiedFlag(true);
			}
		}

		return TRUE;
	}
}

#undef KEY_FORMATINFO
#undef VAL_FORMATINFO_TYPE
#undef VAL_FORMATINFO_VERSION
#undef KEY_PROJECTINFO
#undef VAL_PROJECTINFO_WORKINGDIR
#undef VAL_PROJECTINFO_MAINFILE
#undef CURRENTFORMATVERSION
#undef FORMATTYPE


#define KEY_FORMATINFO							_T("FormatInfo")
#define VAL_FORMATINFO_TYPE						_T("Type")
#define VAL_FORMATINFO_VERSION					_T("Version")

#define KEY_SESSIONINFO							_T("SessionInfo")
#define VAL_SESSIONINFO_ACTIVETAB				_T("ActiveTab")
#define VAL_SESSIONINFO_FRAMECOUNT				_T("FrameCount")
#define VAL_SESSIONINFO_ACTIVEFRAME				_T("ActiveFrame")

#define KEY_FRAMEINFO							_T("Frame%d")

#define CURRENTFORMATVERSION					3
#define	FORMATTYPE								_T("TeXnicCenterProjectSessionInformation")

#define KEY_PREVIEW								_T("Preview")
#define VAL_PREVIEW_FASTMODE					_T("FastMode")
#define VAL_PREVIEW_AUTOBUILDONENTER			_T("AutoBuildOnEnter")
#define VAL_PREVIEW_AUTOBUILDONSAVE				_T("AutoBuildOnSave")
#define VAL_PREVIEW_TEMPLATE					_T("Template")
#define VAL_PREVIEW_DPISETTING					_T("DPISetting")
#define VAL_PREVIEW_DPIVALUE					_T("DPIValue")

void CLaTeXProject::SerializeSession(CIniFile &ini, BOOL bWrite)
{
	LPCTSTR const BookmarksKey = _T("Bookmarks");
	LPCTSTR const FoldingKey = _T("Folding");

	if (bWrite) // Write ////////////////////////////////////////////////
	{
		//+++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++
		//Format information
		ini.SetValue(KEY_FORMATINFO,VAL_FORMATINFO_TYPE,FORMATTYPE);
		ini.SetValue(KEY_FORMATINFO,VAL_FORMATINFO_VERSION,CURRENTFORMATVERSION);

		//Store frame information
		if (m_pwndMainFrame)
		{
			//Get the MDI Childs (sorted by Tabs)
			CArray<CChildFrame*,CChildFrame*> MDIChildArray;

			int nActiveFrame = m_pwndMainFrame->GetMDIChilds(MDIChildArray,true);			
			int actual_frame_count = 0;

			for (int i = 0; i < MDIChildArray.GetSize(); i++)
			{
				// Serialize the document only if it has been saved previously
				if (CPathTool::Exists(MDIChildArray[i]->GetPathNameOfDocument()))
				{
					//Store information for this MDI-window
					CString strKey;
					strKey.Format(KEY_FRAMEINFO,actual_frame_count);

					MDIChildArray[i]->Serialize(ini,strKey,bWrite);
					++actual_frame_count;
				}
				else if (nActiveFrame == i)
				{
					nActiveFrame = -1; // This document has not been saved but was active
				}					   // we don't serialize unsaved documents, reset
			}

			// Set Number of Frames
			ini.SetValue(KEY_SESSIONINFO,VAL_SESSIONINFO_FRAMECOUNT,actual_frame_count);
			// Set active MDI Child
			ini.SetValue(KEY_SESSIONINFO,VAL_SESSIONINFO_ACTIVEFRAME,nActiveFrame);
		}

#pragma region Bookmarks

		Bookmarks.Write(ini,BookmarksKey);

#pragma endregion

#pragma region Folding points

		typedef FileFoldingPointsContainerType::iterator IF;
		std::basic_ostringstream<TCHAR> oss;

		for (IF it = folding_points_.begin(); it != folding_points_.end(); ++it) 
		{
			oss.str(_T(""));
			oss.clear();

			const FoldingPointContainerType& points = it->second;
			std::copy(points.begin(),points.end(),std::ostream_iterator<FoldingPoint,TCHAR>(oss,_T(" ")));

			ini.SetValue(FoldingKey,it->first,oss.str().c_str());
		}

#pragma endregion

#pragma region Preview

		//Save settings in CConfiguration and here as well.
		//Loading a tps overrides the Config, but new projects inherit from the global config
		auto pConfig = CConfiguration::GetInstance();
		ini.SetValue(KEY_PREVIEW, VAL_PREVIEW_FASTMODE, pConfig->m_bPreviewFastMode);
		ini.SetValue(KEY_PREVIEW, VAL_PREVIEW_AUTOBUILDONENTER, pConfig->m_bPreviewAutoBuildOnEnter);
		ini.SetValue(KEY_PREVIEW, VAL_PREVIEW_AUTOBUILDONSAVE, pConfig->m_bPreviewAutoBuildOnSave);
		ini.SetValue(KEY_PREVIEW, VAL_PREVIEW_TEMPLATE, pConfig->m_strPreviewTemplate);
		ini.SetValue(KEY_PREVIEW, VAL_PREVIEW_DPISETTING, pConfig->m_nPreviewDPISetting);
		ini.SetValue(KEY_PREVIEW, VAL_PREVIEW_DPIVALUE, pConfig->m_nPreviewDPIValue);

#pragma endregion

	}
	else // Restore ////////////////////////////////////////////////
	{

#pragma region Bookmarks

		// Restore the bookmarks before the documents are opened,
		// otherwise the bookmarks will not be visible
		Bookmarks.Read(ini,BookmarksKey);

#pragma endregion

#pragma region Folding points
		// Restore the folding points before the views are created
		// otherwise the folding will no be set
		typedef std::multimap<CString,CString> ValueContainerType;
		ValueContainerType FoldingValues;

		folding_points_.clear();

		FoldingPointContainerType points;

		if (ini.GetValues(FoldingKey, FoldingValues))
		{
			std::basic_istringstream<TCHAR> iss;
			typedef std::istream_iterator<FoldingPoint,TCHAR> iterator_type;
			typedef ValueContainerType::iterator I;

			for (I it = FoldingValues.begin(); it != FoldingValues.end(); ++it)
			{
				iss.clear();
				iss.str(static_cast<LPCTSTR>(it->second)); // Value

				points.clear();

				std::copy(iterator_type(iss),iterator_type(),std::back_inserter(points));
				for (size_t ui = 0; ui < points.size(); ui++)
				{
					points[ui].SetContracted(true);
				}

				folding_points_.insert(std::make_pair(it->first,points));
			}
		}

#pragma endregion

#pragma region Preview

		//Save settings in CConfiguration and here as well.
		//Loading a tps overrides the Config, but new projects inherit from the global config
		auto pConfig = CConfiguration::GetInstance();
		pConfig->m_bPreviewFastMode = ini.GetValue(KEY_PREVIEW, VAL_PREVIEW_FASTMODE, pConfig->m_bPreviewFastMode);
		pConfig->m_bPreviewAutoBuildOnEnter = ini.GetValue(KEY_PREVIEW, VAL_PREVIEW_AUTOBUILDONENTER, pConfig->m_bPreviewAutoBuildOnEnter);
		pConfig->m_bPreviewAutoBuildOnSave = ini.GetValue(KEY_PREVIEW, VAL_PREVIEW_AUTOBUILDONSAVE, pConfig->m_bPreviewAutoBuildOnSave);
		pConfig->m_strPreviewTemplate = ini.GetValue(KEY_PREVIEW, VAL_PREVIEW_TEMPLATE, pConfig->m_strPreviewTemplate);
		pConfig->m_nPreviewDPISetting = ini.GetValue(KEY_PREVIEW, VAL_PREVIEW_DPISETTING, pConfig->m_nPreviewDPISetting);
		pConfig->m_nPreviewDPIValue = ini.GetValue(KEY_PREVIEW, VAL_PREVIEW_DPIVALUE, pConfig->m_nPreviewDPIValue);

#pragma endregion

#pragma region Reading format information

		CString strKey;
		const int nFrameCount = ini.GetValue(KEY_SESSIONINFO,VAL_SESSIONINFO_FRAMECOUNT,0);
		const int nActiveFrame = ini.GetValue(KEY_SESSIONINFO,VAL_SESSIONINFO_ACTIVEFRAME,-1);

		//Open all stored frames
		bool bCouldOpenAllFrames = true;
		CChildFrame* pChildToBeActivated = NULL;

		const CString strBaseDir = CPathTool::GetDirectory(ini.GetPath());
		
		LPCTSTR const VAL_FRAMEINFO_DOCPATH = _T("Document");
		LPCTSTR const KEY_VIEWINFO = _T("%s_View%d,%d");

		CString key;
		HWND hwndlock = 0;
		
		if (theApp.GetShowMDITabs())
			hwndlock = ::GetWindow(static_cast<CMDIFrameWnd*>(AfxGetMainWnd())->m_hWndMDIClient,GW_CHILD);

		//Restore the frames
		for (int nFrame=0;nFrame<nFrameCount;nFrame++)
		{
			strKey.Format(KEY_FRAMEINFO,nFrame);
			key.Format(KEY_VIEWINFO, (LPCTSTR)strKey,0,0);			

			CString strDocPath = ini.GetValue(strKey,VAL_FRAMEINFO_DOCPATH,_T(""));

			if (hwndlock) // Reduce flicker
				::LockWindowUpdate(hwndlock);

			if (CDocument* doc = theApp.OpenDocumentFile(CPathTool::GetAbsolutePath(strBaseDir,strDocPath), FALSE)) 
			{
				POSITION pos = doc->GetFirstViewPosition();

				if (pos) {
					if (CChildFrame* f = dynamic_cast<CChildFrame*>(doc->GetNextView(pos)->GetParentFrame())) {
						if (!f->Serialize(ini,strKey,bWrite)) {
							bCouldOpenAllFrames = false;
							f->DestroyWindow();
						}
						else {
							if (nActiveFrame == nFrame)
								pChildToBeActivated = f;
						}
					}
				}
			}
			else if (bCouldOpenAllFrames)
				bCouldOpenAllFrames = false;

			if (hwndlock)
				::LockWindowUpdate(0);
		}

#pragma endregion

		////Restore navigator tab selection
		//m_nInitialNavigatorTab = ini.GetValue(KEY_SESSIONINFO,VAL_SESSIONINFO_ACTIVETAB,0);

		//Activate the frame that was active when closing the project
		if (pChildToBeActivated)
		{
			pChildToBeActivated->ActivateFrame(SW_SHOW);
			//NOTE: We give the focus later to this window
		}

		//Give message, if we could not open all files / frames
		if (!bCouldOpenAllFrames)
		{
			AfxMessageBox(STE_SESSION_RESTORE_NOTALLWINDOWSRESTORED,
			              MB_ICONINFORMATION | MB_OK);
		}
	}
}

/////////////////////////////////////////////////////////////////////
// paths, open, save, etc.

void CLaTeXProject::SetPathName(LPCTSTR lpszPathName)
{
	CProject::SetPathName(lpszPathName);
	SetProjectDirectory(CPathTool::GetDirectory(lpszPathName));
}

void CLaTeXProject::DoProjectSave()
{
	OnSaveProject(GetPathName());
}

void CLaTeXProject::SetMainPath(LPCTSTR lpszMainPath)
{
	if (m_strMainPath != lpszMainPath)
		SetModifiedFlag();
	m_strMainPath = lpszMainPath;
}

const CString& CLaTeXProject::GetMainPath() const
{
	return m_strMainPath;
}

void CLaTeXProject::SetProjectDirectory(LPCTSTR lpszProjectDir)
{
	m_strProjectDir = lpszProjectDir;
}

const CString CLaTeXProject::GetDirectory() const
{
	return m_strProjectDir;
}

const CString CLaTeXProject::GetFilePath(LPCTSTR lpszFile) const
{
	CString strPath;

	SetCurrentDirectory(CPathTool::GetDirectory(m_strMainPath));
	GetFullPathName(lpszFile,MAX_PATH,strPath.GetBuffer(MAX_PATH),0);
	strPath.ReleaseBuffer();

	return strPath;
}

//Returns the full path to the project session file

const CString CLaTeXProject::GetSessionPathName(LPCTSTR lpszPath /*= NULL*/) const
{
	if (!lpszPath && GetPathName().IsEmpty())
		return CString();

	return (CPathTool::GetBase((lpszPath != NULL) ? lpszPath : GetPathName())
	        + _T('.') + TC_PROJECT_SESSION_EXT);
}

void CLaTeXProject::SetRunBibTex(BOOL bRunBibTex)
{
	if (bRunBibTex != m_bUseBibTex)
		SetModifiedFlag();

	m_bUseBibTex = bRunBibTex;
}

void CLaTeXProject::SetRunMakeIndex(BOOL bRunMakeIndex)
{
	if (bRunMakeIndex != m_bUseMakeIndex)
		SetModifiedFlag();

	m_bUseMakeIndex = bRunMakeIndex;
}

BOOL CLaTeXProject::GetRunBibTex() const
{
	return m_bUseBibTex;
}

BOOL CLaTeXProject::GetRunMakeIndex() const
{
	return m_bUseMakeIndex;
}

CString CLaTeXProject::GetWorkingDirectory() const
{
	return CPathTool::GetDirectory(m_strMainPath);
}

void CLaTeXProject::OnProjectProperties()
{
	CProjectPropertyDialog dlg(theApp.m_pMainWnd);
	dlg.m_strProjectDir = GetDirectory();
	dlg.m_strMainFile = m_strMainPath;
	dlg.m_bUseBibTex = m_bUseBibTex;
	dlg.m_bUseMakeIndex = m_bUseMakeIndex;
	dlg.m_strLanguageCurrent = m_strProjectLanguage;
	dlg.m_strDialectCurrent = m_strProjectDialect;

	if (dlg.DoModal() != IDOK)
		return;

	if (m_strMainPath != dlg.m_strMainFile ||
	        m_bUseBibTex != dlg.m_bUseBibTex ||
	        m_bUseMakeIndex != dlg.m_bUseMakeIndex ||
			m_strProjectLanguage != dlg.m_strLanguageCurrent ||
	        m_strProjectDialect != dlg.m_strDialectCurrent)
	{
		SetModifiedFlag();
	}

	m_strMainPath = dlg.m_strMainFile;
	m_bUseBibTex = dlg.m_bUseBibTex;
	m_bUseMakeIndex = dlg.m_bUseMakeIndex;
	m_strProjectLanguage = dlg.m_strLanguageCurrent;
	m_strProjectDialect = dlg.m_strDialectCurrent;

	//Restart the speller on the new language - that call is cheap (speller only reloaded on new language)
	theApp.NewSpeller(m_strProjectLanguage, m_strProjectDialect);
}

void CLaTeXProject::OnProjectOpenMainfile()
{
	theApp.OpenLatexDocument(m_strMainPath,FALSE,-1,FALSE,false);
}


/////////////////////////////////////////////////////////////////////
// implementation of CStructureParserHandler virtuals

void CLaTeXProject::OnParsingFinished(BOOL bSuccess)
{
	// always report back, since the main thread needs to know about failures as well
	LastParseResult = bSuccess ? ParseResult::Succeeded : ParseResult::Failed;

	// synchronize with main thread
	// We are in the parser thread and must not wait for the main thread here,
	// because the main thread waits for us in OnClosing(). Hence, post instead of send.
	theApp.m_pMainWnd->PostMessage(WM_COMMAND,(WPARAM)ID_PROJECT_PARSED);
}


/////////////////////////////////////////////////////////////////////
// manage project parsing

void CLaTeXProject::OnProjectParse()
{
	if (IsClosing()) return;

	// parser is still running? => parse again when it is done, see OnProjectParsed()
	if (!m_bCanParse)
	{
		bReparseRequested = true;
		return;
	}

	bReparseRequested = false;

	//// Update the background speller thread
	//AfxGetMainWnd()->PostMessage(WM_COMMAND,ID_BG_UPDATE_PROJECT);

	// change to working dir
	SetCurrentDirectory(CPathTool::GetDirectory(m_strMainPath));

	// start parsing
	m_bCanParse = FALSE;
	if (!m_pStructureParser->StartParsing(m_strMainPath,GetWorkingDirectory())) m_bCanParse = TRUE;
}

void CLaTeXProject::OnProjectParsed()
{
	// ignore late messages from a project that has been closed already
	const ParseResult Result = LastParseResult.exchange(ParseResult::None);
	if (Result == ParseResult::None) return;

	// The parser thread posted the message shortly before its end. Let it finish, before we possibly start
	// the next one. This cannot dead lock, since the thread does not wait for us anymore.
	WaitForSingleObject(m_pStructureParser->m_evtParsingDone,INFINITE);

	// keep showing the last good structure, if parsing failed
	if (Result == ParseResult::Succeeded)
	{
		m_pStructureParser->GetStructureItems(&m_aStructureItems);

		// the indices refer to the old items. The views set them again, if they can restore their selection.
		SelectedStructureItems.clear();
		UpdateAllViews(NULL,COutputDoc::hintParsingFinished,(CObject*) & m_aStructureItems);
	}

	m_bCanParse = TRUE;

	// catch up on requests that came in while parsing
	if (bReparseRequested) OnProjectParse();
}

void CLaTeXProject::SetSelectedStructureItems(const std::vector<int>& ItemIndices)
{
	SelectedStructureItems.clear();

	//The views may still show items from before the last parsing. We only keep what exists.
	for (const int Index : ItemIndices)
	{
		if (Index >= 0 && Index < static_cast<int>(m_aStructureItems.size())) SelectedStructureItems.push_back(Index);
	}
}


StructureItemContainer CLaTeXProject::GetSelectedStructureItems() const
{
	StructureItemContainer Items;

	for (const int Index : SelectedStructureItems)
	{
		Items.push_back(m_aStructureItems[Index]);
	}

	return Items;
}


void CLaTeXProject::OnUpdateItemCmd(CCmdUI* pCmdUI)
{
	// disable command, if no valid item is selected
	if (SelectedStructureItems.empty())
	{
		pCmdUI->Enable(FALSE);
		return;
	}

	// what do we have in the selection?
	bool bHasLabels = false;
	bool bHasBibItems = false;

	for (const int Index : SelectedStructureItems)
	{
		if (m_aStructureItems[Index].HasLabels()) bHasLabels = true;
		if (m_aStructureItems[Index].GetType() == StructureItem::bibItem) bHasBibItems = true;
	}

	// check commands
	const bool bSingleItem = (SelectedStructureItems.size() == 1);
	const StructureItem &si = m_aStructureItems[SelectedStructureItems.front()];

	switch (pCmdUI->m_nID)
	{
		case ID_ITEM_GOTO: // works on a single item only
			switch (si.m_nType)
			{
				case StructureItem::texFile :
				case StructureItem::bibFile :
					pCmdUI->Enable(bSingleItem && !si.GetPath().IsEmpty());
					break;
				default:
					pCmdUI->Enable(bSingleItem && si.GetLine() > 0 && !si.GetPath().IsEmpty());
			}
			break;

		case ID_ITEM_INSERT_PAGEREF: // makes no sense for BibTeX entries
			pCmdUI->Enable(!bHasBibItems && bHasLabels && theApp.GetActiveLaTeXView());
			break;
		case ID_ITEM_INSERT_LABEL:
		case ID_ITEM_INSERT_REF:
			pCmdUI->Enable(bHasLabels && theApp.GetActiveLaTeXView());
			break;
		default: // works on a single item only
			pCmdUI->Enable(bSingleItem);
	}
}

void CLaTeXProject::OnItemProperties()
{
	if (SelectedStructureItems.size() != 1)
		return;

	CItemPropertyDialog dialog(m_aStructureItems[SelectedStructureItems.front()]);
	dialog.DoModal();
}

void CLaTeXProject::OnItemGoto()
{
	if (SelectedStructureItems.size() != 1)
		return;

	const StructureItem &si = m_aStructureItems[SelectedStructureItems.front()];

	switch (si.GetType())
	{
		case StructureItem::texFile :
		case StructureItem::bibFile :
			theApp.OpenLatexDocument(GetFilePath(si.GetPath()),FALSE,-1,FALSE,false);
			break;
		case StructureItem::missingTexFile :
		case StructureItem::missingGraphicFile :
		case StructureItem::missingBibFile :
		case StructureItem::graphicFile :
			theApp.OpenLatexDocument(GetFilePath(si.GetComment()),FALSE,si.GetLine(),FALSE,false);
			break;
		default:
			theApp.OpenLatexDocument(GetFilePath(si.GetPath()),FALSE,si.GetLine(),FALSE,false);
	}
}

void CLaTeXProject::OnItemInsertLabel()
{
	if (SelectedStructureItems.empty())
		return;

	LaTeXView *pView = theApp.GetActiveLaTeXView();

	if (!pView)
		return;

	pView->InsertText(FormatLabel(GetSelectedStructureItems()));
	pView->SetFocus();
}

void CLaTeXProject::OnItemInsertPageref()
{
	if (SelectedStructureItems.empty())
		return;

	LaTeXView *pView = theApp.GetActiveLaTeXView();
	if (!pView)
		return;

	pView->InsertText(FormatPageRef(GetSelectedStructureItems()));
	pView->SetFocus();
}

void CLaTeXProject::OnItemInsertRef()
{
	if (SelectedStructureItems.empty())
		return;

	LaTeXView *pView = theApp.GetActiveLaTeXView();
	
	if (!pView)
		return;

	pView->InsertText(FormatRef(GetSelectedStructureItems()));
	pView->SetFocus();
}

const CString CLaTeXProject::FormatPageRef(const StructureItemContainer& Items)
{
	CString Result;

	for (const StructureItem& Item : Items)
	{
		if (!Item.HasLabels()) continue;

		if (!Result.IsEmpty()) Result += _T(", ");
		Result += AfxFormatString1(STE_LATEX_PAGEREF,Item.GetLabel());
	}

	return Result;
}


const CString CLaTeXProject::FormatRef(const StructureItemContainer& Items)
{
	CString Result;

	for (StructureItemContainer::const_iterator it = Items.begin(); it != Items.end();)
	{
		CString Reference;

		if (it->GetType() == StructureItem::bibItem)
		{
			//We collect all directly following bibliography items, since \cite takes several keys at once.
			StructureItemContainer BibItems;
			for (; it != Items.end() && it->GetType() == StructureItem::bibItem; ++it)
			{
				if (it->HasLabels()) BibItems.push_back(*it);
			}

			if (!BibItems.empty()) Reference = AfxFormatString1(STE_LATEX_CITE,FormatLabel(BibItems));
		}
		else
		{
			if (it->HasLabels())
			{
				const UINT FormatID = (it->GetType() == StructureItem::equation) ? STE_LATEX_EQREF : STE_LATEX_REF;
				Reference = AfxFormatString1(FormatID,it->GetLabel());
			}
			++it;
		}

		if (!Result.IsEmpty() && !Reference.IsEmpty()) Result += _T(", ");
		Result += Reference;
	}

	return Result;
}


const CString CLaTeXProject::FormatLabel(const StructureItemContainer& Items)
{
	CString Result;
	bool bFirst = true;

	for (const StructureItem& Item : Items)
	{
		if (!Item.HasLabels()) continue;

		//We cannot test for an empty result here, because the first label might be empty.
		if (!bFirst) Result += _T(", ");
		Result += Item.GetLabel();
		bFirst = false;
	}

	return Result;
}


void CLaTeXProject::OnSpellProject()
{
	Speller* pSpell = theApp.GetSpeller();

	if (pSpell == NULL)
		return;

	SpellCheckDlg dlg(NULL,NULL);
	dlg.SetShowDoneMessage(false);
	dlg.SetCheckSelectionOnly(false);

	// Get own copy of structure items.
	StructureItemContainer aStructureItems;
	m_pStructureParser->GetStructureItems(&aStructureItems);

	for (std::size_t i = 0; i < aStructureItems.size(); ++i)
	{
		StructureItem& si = aStructureItems[i];

		if (si.m_nType == StructureItem::texFile)
		{
			bool bWasOpen = true;
			LaTeXDocument* pDoc = dynamic_cast<LaTeXDocument*>(theApp.GetOpenLatexDocument(GetFilePath(si.GetPath()),FALSE));

			if (pDoc == NULL)
			{
				pDoc = dynamic_cast<LaTeXDocument*>(theApp.OpenLatexDocument(GetFilePath(si.GetPath()),FALSE,-1,FALSE,false));
				bWasOpen = false;
			}

			if (pDoc == NULL)
			{
				// Can't open document, try another one.
				continue;
			}

			LaTeXView* pView = static_cast<LaTeXView*>(pDoc->GetView());

			ASSERT(pView);

			if (pView == NULL)
			{
				// View is NULL??
				continue;
			}

			dlg.Reset(pView,pSpell);

			// Save selection
			long ptStart = pView->GetCtrl().GetSelectionStart();
			long ptEnd = pView->GetCtrl().GetSelectionEnd();

			int result = dlg.DoModal();

			// Restore selection
			pView->GetCtrl().SetSel(ptStart,ptEnd);

			if (!bWasOpen) 
			{
				//pView->SendMessage(WM_COMMAND,ID_FILE_CLOSE); // WM_COMMAND causes heap corruption
				pDoc->OnCloseDocument();
			}

			if (result == IDABORT)
				break;

			else if (result != IDOK)
				if (AfxMessageBox(AfxLoadString(IDS_SPELL_CONTINUE),MB_YESNO | MB_ICONQUESTION) != IDYES)
					break;
		}
	}
}

BOOL CLaTeXProject::CreateProjectViews()
{
	ASSERT(m_pwndMainFrame);
	m_pwndMainFrame->OnOpenProject(this);

	// Documents opened before the project, e.g., the one a new project is
	// created from, have plain markers: they become bookmarks now
	POSITION pos = theApp.GetFirstDocTemplatePosition();

	while (pos)
	{
		CDocTemplate* t = theApp.GetNextDocTemplate(pos);
		POSITION pos1 = t->GetFirstDocPosition();

		while (pos1)
		{
			if (CodeDocument* doc = DYNAMIC_DOWNCAST(CodeDocument,t->GetNextDoc(pos1)))
				doc->AttachBookmarks();
		}
	}

	return TRUE;
}

void CLaTeXProject::DeleteProjectViews()
{
	ASSERT(m_pwndMainFrame);
	m_pwndMainFrame->OnCloseProject(this);
}

Interfaces::IProject *CLaTeXProject::GetProjectInterface()
{
	m_xProject.AddRef();
	return &m_xProject;
}


//-------------------------------------------------------------------
// class CLaTeXProject::XProject
//-------------------------------------------------------------------

IMPLEMENT_AGGREGATED_IUNKNOWN(CLaTeXProject,Project);

CString CLaTeXProject::XProject::GetTitle_() const
{
	GET_OUTER(CLaTeXProject,Project);

	return pThis->GetTitle();
}

CString CLaTeXProject::XProject::GetPath_() const
{
	GET_OUTER(CLaTeXProject,Project);

	return pThis->GetWorkingDirectory();
}

CString CLaTeXProject::XProject::GetMainFile_() const
{
	GET_OUTER(CLaTeXProject,Project);

	return pThis->GetMainPath();
}

BOOL CLaTeXProject::XProject::GetUsesBibTex_() const
{
	GET_OUTER(CLaTeXProject,Project);

	return pThis->GetRunBibTex();
}

void CLaTeXProject::XProject::SetUsesBibTex_(BOOL bUsesBibTex)
{
	GET_OUTER(CLaTeXProject,Project);

	pThis->SetRunBibTex(bUsesBibTex);
}

BOOL CLaTeXProject::XProject::GetUsesMakeIndex_() const
{
	GET_OUTER(CLaTeXProject,Project);

	return pThis->GetRunMakeIndex();
}

void CLaTeXProject::XProject::SetUsesMakeIndex_(BOOL bUsesMakeIndex)
{
	GET_OUTER(CLaTeXProject,Project);

	pThis->SetRunMakeIndex(bUsesMakeIndex);
}

int CLaTeXProject::GetInitialNavigatorTabIndex() const
{
	if (m_nInitialNavigatorTab < 0 || m_nInitialNavigatorTab > 3)
		m_nInitialNavigatorTab = 0;

	return m_nInitialNavigatorTab;
}

const StructureItemContainer& CLaTeXProject::GetStructureItems() const
{
	return m_aStructureItems;
}

const CString CLaTeXProject::GetIgnoredWordsFileName() const
{
	return GetDirectory() + _T("\\") + GetTitle() + _T(".tiw");
}

BookmarkStore& CLaTeXProject::GetBookmarkStore()
{
	return Bookmarks;
}

void CLaTeXProject::GoToBookmark(BookmarkId id)
{
	if (!Bookmarks.Find(id))
		return;

	const CString path = Bookmarks.ToAbsolute(Bookmarks.GetKey(id));

	// Opening the file might move the bookmark to the line its text is on
	if (theApp.OpenLatexDocument(path) && Bookmarks.Find(id))
		theApp.OpenLatexDocument(path,FALSE,Bookmarks.GetLine(id) + 1);
}

bool CLaTeXProject::GetFoldingPoints( const CString& filename, FoldingPointContainerType& points ) const
{
	bool result = false;
	points.clear();

	const CString name = CPathTool::GetRelativePath(GetDirectory(),filename,TRUE,FALSE);

	FileFoldingPointsContainerType::const_iterator it = folding_points_.find(name);

	if (it != folding_points_.end())
	{
		points = it->second;
		result = true;
	}

	return result;
}

void CLaTeXProject::SetFoldingPoints(const CString& filename, const FoldingPointContainerType& points)
{
	const CString name = CPathTool::GetRelativePath(GetDirectory(),filename,TRUE,FALSE);

	if (!points.empty())		
		folding_points_[name] = points;
	else
		folding_points_.erase(name);
}

CString CLaTeXProject::GetFullPath(const StructureItem& item) const
{
	CString result;

	if (item.IsMainProjectFile())
		result = item.GetPath();
	else
		result = CPathTool::GetAbsolutePath(CPathTool::GetDirectory(GetMainPath()),
			item.GetPath());
	
	return result;
}
