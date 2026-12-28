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
#pragma once

#include <atomic>
#include <vector>
#include <map>
#include <functional>

#include "OutputInfo.h"
#include "StructureParser.h"
#include "StructureTreeCtrl.h"
#include "Project.h"
#include "IProject.h"
#include "BookmarkStore.h"
#include "FoldingPoint.h"

class CMainFrame;

class CLaTeXProject :
			public CProject,
			public CStructureParserHandler
{
protected:
	CLaTeXProject(); // Dynamische Erstellung verwendet geschützten Konstruktor
	DECLARE_DYNCREATE(CLaTeXProject)

public:
	virtual ~CLaTeXProject();

// operations
public:
	/**
	Specifies whether to run BibTeX or not.
	 */
	void SetRunBibTex(BOOL bRunBibTex);

	/**
	Specifies whether to run MakeIndex or not.
	 */
	void SetRunMakeIndex(BOOL bRunMakeIndex);

	/**
	Returns TRUE if BibTeX should be run on compilation and FALSE
	otherwise.
	 */
	BOOL GetRunBibTex() const;

	/**
	Returns TRUE if MakeIndex should be run on compilation and FALSE
	otherwise.
	 */
	BOOL GetRunMakeIndex() const;

	/**
	Sets the path of the main file of this project.

	@param lpszMainPath
	        Path of the file that is the main file for this project. This
	        file is send to the latex-compiler.
	 */
	void SetMainPath(LPCTSTR lpszMainPath);

	/**
	Gets the path of the main file of this project.

	@return
	        The path of the file that is the main file for this project. The
	        returned string is empty, if no main file has been set.
	 */
	const CString& GetMainPath() const;

	/**
	Gets the working directory for this project.

	@return
	        The working directory for this project. Latex will generate its
	        output in this directory. The returned string is empty, if no
	        working directory is set.
	 */
	CString GetWorkingDirectory() const;

	/**
	Sets the project's directory.

	@param lpszProjectDir
	        The full path of the directory, the project file is placed in.
	 */
	void SetProjectDirectory(LPCTSTR lpszProjectDir);

	/**
	Gets the directory, the project file is placed in.
	 */
	const CString GetDirectory() const;

	/**
	Returns the full path of the specified file in the project.

	@param lpszFile
	        File to get the full path for.
	 */
	const CString GetFilePath(LPCTSTR lpszFile) const;

	/**
	Returns the full path to the project session file
	 */
	const CString GetSessionPathName(LPCTSTR lpszPath = NULL) const;

	/**
	Returns the full path to the project-specific spell checker file for ignoring words.
	 */
	const CString GetIgnoredWordsFileName() const;

	/** Sets the structure items that the item commands work on, e.g., Go to or Insert Reference.

		This is the selection of the active view: every view showing structure items calls this
		when its selection changes and when it receives the focus. The entire selection is replaced.

		@param ItemIndices Indices into the structure items in the order in which they shall be inserted.
			Can be empty. Invalid indices are ignored.
	*/
	void SetSelectedStructureItems(const std::vector<int>& ItemIndices);

	/** Returns copies of the selected structure items.

		@return The items in the order given to SetSelectedStructureItems(). Can be empty.
	*/
	StructureItemContainer GetSelectedStructureItems() const;

	void DoProjectSave();

	Interfaces::IProject *GetProjectInterface();

// implementation helpers
protected:
	/**
	Called for serializing project's properties.

	@param ini
	        The ini-file, the project's information should be read from
	        or written to. You do not have to call the Read() or Write()
	        method of the ini file object. That is done by the framework.
	@param bWrite
	        FALSE if the information should be loaded from the ini file,
	        TRUE if it should be written to.

	@return
	        Should return FALSE only, if the important project data has
	        not been read successfully and TRUE otherwise.
	 */
	BOOL Serialize(CIniFile &ini, BOOL bWrite);

	/**
	Called to serialize the project's session (open documents, etx.).

	@param ini
	        The ini-file to read the session from or to write the session to.
	@param bWrite
	        FALSE if the session should be read from the file, TRUE if it
	        should be written to the file.
	 */
	void SerializeSession(CIniFile &ini, BOOL bWrite);

	void DeleteProjectViews();
	BOOL CreateProjectViews();

//Statics
public:
	///Returns a possible project file name, if doc (tex) file name is given.
	static CString GetProjectFileNameFromDoc(LPCTSTR lpszDocPathName);

	/** Checks for an existing project file given by lpszPathName.

	        Asks the user to load the exiting project file.

	        @returns true, if the existing one shall be loaded.
	        @returns false, if no project is existing or the user does not care about it.
	 */
	static bool CheckExistingProjectFile(LPCTSTR lpszPathName);

public:
	virtual void SetPathName(LPCTSTR lpszPathName);

protected:
	virtual void OnClosing();
	virtual BOOL OnOpenProject(LPCTSTR lpszPathName);
	virtual BOOL OnNewProjectFromDoc(LPCTSTR lpszDocPathName);
	virtual BOOL OnSaveProject(LPCTSTR lpszPathName);
	virtual BOOL SaveModified();
	virtual BOOL OnNewProject();

// debugging
public:
#ifdef _DEBUG
	virtual void AssertValid() const;
	virtual void Dump(CDumpContext& dc) const;
#endif

// message handlers
protected:
	CMainFrame* m_pwndMainFrame;
	//CWorkspaceBar* m_pwndWorkspaceBar;
	//COutputBar* m_pwndOutputBar;

	//{{AFX_MSG(CLaTeXProject)
	afx_msg void OnProjectProperties();
	afx_msg void OnProjectOpenMainfile();
	afx_msg void OnNextBadbox();
	afx_msg void OnProjectParsed();
	afx_msg void OnProjectParse();
	afx_msg void OnItemProperties();
	afx_msg void OnUpdateItemCmd(CCmdUI* pCmdUI);
	afx_msg void OnItemGoto();
	afx_msg void OnItemInsertPageref();
	afx_msg void OnItemInsertRef();
	afx_msg void OnItemInsertLabel();
	afx_msg void OnSpellProject();
	//}}AFX_MSG
	DECLARE_MESSAGE_MAP()

// CStructureParserHandler virtuals
public:
	/** @see CStructureParserHandler::OnParsingFinished */
	virtual void OnParsingFinished(BOOL bSuccess);

	/// Returns the bookmarks of all files of the project.
	BookmarkStore& GetBookmarkStore();

	/// Opens the file of the bookmark and goes to its line.
	void GoToBookmark(BookmarkId id);

	bool GetFoldingPoints(const CString& filename, FoldingPointContainerType& points) const;

	CString GetFullPath(const StructureItem& item) const;

// properties
protected:
	/** path of the main latex-file of the project */
	CString m_strMainPath;

	/** Path of the directory, the project file is placed in */
	CString m_strProjectDir;

	/** TRUE if the project uses BibTeX */
	BOOL m_bUseBibTex;

	/** TRUE if the project uses MakeIndex */
	BOOL m_bUseMakeIndex;

	/** Project specific used language and dialect **/
	CString m_strProjectLanguage;
	CString m_strProjectDialect;

// attributes
public:
	/** Contains result of parsing. */
	StructureItemContainer m_aStructureItems;

	const StructureItemContainer& GetStructureItems() const;
	//void SetStructureItems(const StructureItemContainer& val);

protected:
	/** Pointer to the structure parser object that parses the project structure */
	CStructureParser *m_pStructureParser;

	///Indices of the structure items selected in the active view. See SetSelectedStructureItems().
	std::vector<int> SelectedStructureItems;

private:
	/** TRUE, if we are allowed to parse the project, FALSE otherwise. */
	BOOL m_bCanParse;

	///Outcome of a parser run that has not been processed by OnProjectParsed() yet.
	enum class ParseResult
	{
		///There is nothing to process.
		None,
		///Parsing failed or was canceled.
		Failed,
		///Parsing was successful, new structure items are available.
		Succeeded
	};

	/** Result of the last parser run.

		Written by the parser thread in OnParsingFinished(), consumed by the UI thread in OnProjectParsed().
		We post ID_PROJECT_PARSED, so the message may arrive after its project has been closed
		and then ends up at the next project. That one finds None here and ignores the message.
	*/
	std::atomic<ParseResult> LastParseResult;

	///True, if parsing was requested while the parser was running. We parse once more when it is done. UI thread only.
	bool bReparseRequested;

	/** TRUE, if we can start latex compiler, FALSE otherwise. */
	BOOL m_bCanRunLatex;

	///** View which shows the document structure. */
	//CStructureView* m_pwndStructureView;

	///** View which shows all objects of the document. */
	//CEnvironmentView* m_pwndEnvironmentView;

	///** View which shows all files of the document. */
	//CFileView* m_pwndFileView;

	///** View which shows all bibtex items the document. */
	//CBibView* m_pwndBibView;

	/**
	After loading the project, this is the index of the navigator
	tab to activate.
	 */
	mutable int m_nInitialNavigatorTab;

private:
	///The bookmarks of the project.
	///Bookmarks are stored for any file as long as the project is open.
	///This is also true for files that do not "belong" to this project
	///in terms of parsing. This is quite by design.
	BookmarkStore Bookmarks;

	typedef std::map<CString,FoldingPointContainerType> FileFoldingPointsContainerType;
	FileFoldingPointsContainerType folding_points_;

	CBaseTabbedPane* tabbed_pane_;

// aggregates
public:
	DECLARE_INTERFACE_MAP()

	BEGIN_INTERFACE_PART(Project, InterfaceImplementationWrappers::IProject)
		CString GetTitle_() const;
		CString GetPath_() const;
		CString GetMainFile_() const;
		BOOL GetUsesBibTex_() const;
		void SetUsesBibTex_(BOOL bUseBibTex);
		BOOL GetUsesMakeIndex_() const;
		void SetUsesMakeIndex_(BOOL bUseMakeIndex);
	END_INTERFACE_PART(Project)

	int GetInitialNavigatorTabIndex() const;

public:
	/** Creates the LaTeX code for referencing the given items.

		Successive bibliography items are combined to a single citation: \cite{a, b, c}.
		All other items get their own command, since \ref and \eqref accept only one label.

		@param Items The items to reference. Those without a label are left out.
		@return The LaTeX code. Empty, if there is no label at all.
	*/
	static const CString FormatRef(const StructureItemContainer& Items);

	/** Creates the LaTeX code for referencing the pages of the given items.

		@param Items The items to reference. Those without a label are left out.
		@return The LaTeX code. Empty, if there is no label at all.
	*/
	static const CString FormatPageRef(const StructureItemContainer& Items);

	/** Lists the labels of the given items separated by commas.

		Empty and duplicate BibTeX keys are part of the list. They indicate problems in the BibTeX file,
		and the user shall see them. We only skip items that never got a label, e.g., a section without \label.

		@param Items The items whose labels shall be listed.
		@return The labels. Empty, if there is no label at all.
	*/
	static const CString FormatLabel(const StructureItemContainer& Items);
	void SetFoldingPoints(const CString& filename, const FoldingPointContainerType& points);
};
