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

#pragma once
#include "WorkspacePane.h"
#include "PreviewImageView.h"
#include "PrivateToolBar.h"
#include "ProjectView.h"


/** This pane contains and manages the preview and its toolbar.
*
*/
class PreviewImagePane : public WorkspacePane, public CProjectView
{
//Friends
//Types
public:
	///Enum for DPI settings
	enum DPISettings
	{
		Auto
		,DPI75
		,DPI150
		,DPI300
		,DPI600
		,DPI900
		,DPI1200
	};


//Construction / Deconstruction
public:
    PreviewImagePane();
    virtual ~PreviewImagePane() = default;
	DECLARE_DYNAMIC(PreviewImagePane)

//Messages
protected:
	DECLARE_MESSAGE_MAP()
	afx_msg int OnCreate(LPCREATESTRUCT lpCreateStruct);

	///Triggers reloading the preview image from disk.
	LRESULT Update(WPARAM wParam, LPARAM lParam);

	///Starts the progress animation.
	LRESULT StartProgress(WPARAM wParam, LPARAM lParam);

	///Stops the progress animation.
	LRESULT StopProgress(WPARAM wParam, LPARAM lParam);

	void OnRefresh();

	void OnUpdateFastMode(CCmdUI* pCmdUI);
	void OnFastMode();

	void OnUpdateAutoBuildOnEnter(CCmdUI* pCmdUI);
	void OnAutoBuildOnEnter();
	void OnUpdateAutoBuildOnSave(CCmdUI* pCmdUI);
	void OnAutoBuildOnSave();

	void OnUpdateCancel(CCmdUI* pCmdUI);
	void OnCancel();

	///Opens the output window of the preview build, which helps to understand errors.
	///A similar command exists in the main menu for toggling the preview output window.
	///By design, we just open it here.
	void OnShowOutput();

	void OnTemplateEdit();
	void OnTemplateCreate();
	void OnTemplateScan();

	void OnZoomIn();
	void OnUpdateZoomOut(CCmdUI* pCmdUI);
	void OnZoomOut();
	void OnUpdateZoomFit(CCmdUI* pCmdUI);
	void OnZoomFit();

	void OnUpdateDPI(CCmdUI* pCmdUI);
	void OnDPI(UINT nID);

	void OnUpdateTemplateSelect(CCmdUI* pCmdUI);
	void OnTemplateSelect();

//Methods
public:
	///Scans for templates in the preview directory and add their names to the drop down.
	void FillTemplateDropDown();

	///Sets the DPI value to the global config, so that the preview runs can use it via Placeholders.
	void SetDPIValue();

	///CProjectView-Interface function for clearing content when the project closes.
	virtual void Clear();

protected:
	///Returns a pointer to the drop down for the templates.
	CMFCToolBarComboBoxButton* GetTemplateDropDown();

	/** Helper function for cancelling the preview build.
		
		@param bOnlyWhenFastMode
		If true, the preview build will only be cancelled
		if we are in fast mode.
	*/
	void CancelPreviewBuild(const bool bOnlyWhenFastMode);

//Attributes
public:
protected:
	///The window responsible for showing, zooming, panning the preview image.
	CPreviewImageView View;

	///A toolbar with commands related to preview templates, resolution and other aspects.
	PrivateToolBar Toolbar;
};
