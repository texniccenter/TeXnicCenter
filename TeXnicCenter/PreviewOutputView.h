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
#include "OutputView.h"

class CPreviewOutputView : public COutputView
{
	DECLARE_DYNCREATE(CPreviewOutputView)

// construction/destruction
public:
	CPreviewOutputView();
	virtual ~CPreviewOutputView();

//Methods
public:
	void Visit(OutputViewVisitor& v);

//Overrides
protected:
	//virtual void OnUpdate(COutputView* pSender, LPARAM lHint, CObject* pHint);

//{{AFX_VIRTUAL(CPreviewOutputView )
protected:
	//}}AFX_VIRTUAL

//Debugging
protected:
#ifdef _DEBUG
	virtual void AssertValid() const;
	virtual void Dump(CDumpContext& dc) const;
#endif

//Message Handlers
protected:
	//{{AFX_MSG(CPreviewOutputView )
	//}}AFX_MSG
	DECLARE_MESSAGE_MAP()

//Attributes
public:
};
