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
#include "resource.h"
#include "LatexProject.h"
#include "configuration.h"
#include "NavigatorView.h"
#include "OleDrop.h"
#include "TeXnicCenter.h"

IMPLEMENT_DYNAMIC(NavigatorTreeCtrl, CTreeCtrl)

BEGIN_MESSAGE_MAP(NavigatorTreeCtrl,CTreeCtrl)
	ON_NOTIFY_REFLECT(TVN_SELCHANGED,&NavigatorTreeCtrl::OnSelChanged)
	ON_NOTIFY_REFLECT(NM_SETFOCUS,&NavigatorTreeCtrl::OnNMSetFocus)
	ON_WM_CREATE()
	ON_WM_SYSCOLORCHANGE()
	ON_WM_LBUTTONDBLCLK()
	ON_WM_DESTROY()
	ON_WM_CONTEXTMENU()
	ON_NOTIFY_REFLECT(TVN_BEGINDRAG, &NavigatorTreeCtrl::OnTvnBeginDrag)
	ON_COMMAND(IDOK, &NavigatorTreeCtrl::OnEnter)
END_MESSAGE_MAP()


NavigatorTreeCtrl::NavigatorTreeCtrl()
: m_bFirstTime(TRUE)
{
	const int cx = 16;
	m_images.Attach(::ImageList_LoadImage(AfxGetInstanceHandle(),
							MAKEINTRESOURCE(IDB_ITEM_TYPES),cx,1,RGB(255,0,255),IMAGE_BITMAP,
							LR_CREATEDIBSECTION));

	// Use the LaTeX icon used for the shell
	HICON icon = static_cast<HICON>(::LoadImage(AfxGetResourceHandle(),
		MAKEINTRESOURCE(IDR_LATEXDOCTYPE), IMAGE_ICON, cx, cx, LR_CREATEDIBSECTION));
	m_images.Replace(StructureItem::texFile, icon);
	::DestroyIcon(icon);
}

NavigatorTreeCtrl::~NavigatorTreeCtrl()
{
}

BOOL NavigatorTreeCtrl::Create(CWnd *pwndParent)
{
	ASSERT(pwndParent && IsWindow(pwndParent->m_hWnd));
	if (!pwndParent || !IsWindow(pwndParent->m_hWnd))
		return FALSE;

	CRect rect;
	pwndParent->GetClientRect(rect);

	DWORD style = WS_CHILD | WS_VISIBLE | WS_CLIPCHILDREN | WS_CLIPSIBLINGS | TVS_LINESATROOT | TVS_DISABLEDRAGDROP |
		TVS_HASBUTTONS | TVS_SHOWSELALWAYS;

	style |= TVS_TRACKSELECT;

	// Override, Windows XP or higher theme thin edge
	BOOL result = CWnd::CreateEx(WS_EX_CLIENTEDGE,WC_TREEVIEW,0,style,rect,pwndParent,0);

	if (result)
	{
		::SetWindowTheme(m_hWnd,L"explorer",0);

		const DWORD exstyle =
							  TVS_EX_DOUBLEBUFFER
							//| TVS_EX_FADEINOUTEXPANDOS
							//| TVS_EX_AUTOHSCROLL
							| TVS_EX_RICHTOOLTIP;

		SendMessage(TVM_SETEXTENDEDSTYLE, exstyle, exstyle);
	}

	return result;
}

CString NavigatorTreeCtrl::GetItemPath(HTREEITEM hItem) const
{
	if (!hItem)
		return CString(_T(""));

	CString strPath = GetItemText(hItem);
	HTREEITEM hParent = hItem;

	while ((hParent = GetParentItem(hParent)) != NULL)
		strPath = GetItemText(hParent) + _T('\n') + strPath;

	return strPath;
}

HTREEITEM NavigatorTreeCtrl::GetItemByPath(LPCTSTR lpszPath) const
{
	ASSERT(lpszPath);

	HTREEITEM hItem = GetNextItem(NULL,TVGN_ROOT);
	CString strPath(lpszPath);
	CString strSubString;
	int nSeparator;
	BOOL bFound = FALSE;

	// get text of first item to find
	nSeparator = strPath.Find(_T('\n'));
	strSubString = strPath.Left((nSeparator == -1) ? strPath.GetLength() : nSeparator);
	if (nSeparator == -1)
		strPath.Empty();
	else
		strPath = strPath.Right(strPath.GetLength() - nSeparator - 1);

	// get item with specified path
	while (hItem && !bFound)
	{
		// find item in the current plain
		if (GetItemText(hItem) == strSubString)
		{
			if (strPath.IsEmpty())
				return hItem;
			else if (ItemHasChildren(hItem))
			{
				hItem = GetChildItem(hItem);

				// get text of next item to find
				nSeparator = strPath.Find(_T('\n'));
				strSubString = strPath.Left((nSeparator == -1) ? strPath.GetLength() : nSeparator);
				if (nSeparator == -1)
					strPath.Empty();
				else
					strPath = strPath.Right(strPath.GetLength() - nSeparator - 1);
			}
			else
				hItem = GetNextSiblingItem(hItem);
		}
		else
			hItem = GetNextSiblingItem(hItem);
	}

	return hItem;
}

void NavigatorTreeCtrl::GetExpandedItems(CStringArray &astrExpandedItems) const
{
	HTREEITEM hItem = GetNextItem(NULL,TVGN_ROOT);
	BOOL bStart = TRUE;

	astrExpandedItems.RemoveAll();

	while ((hItem = GetNextExpandedItem(hItem,bStart)) != 0)
	{
		astrExpandedItems.Add(GetItemPath(hItem));
		bStart = FALSE;
	}
}

void NavigatorTreeCtrl::ExpandItems(const CStringArray &astrItems)
{
	HTREEITEM hItem;

	for (int i = 0; i < astrItems.GetSize(); i++)
	{
		hItem = GetItemByPath(astrItems[i]);
		if (hItem)
			Expand(hItem,TVE_EXPAND);
	}
}

void NavigatorTreeCtrl::ExpandItemsByLevel(const int nLevel)
{
	//Safety
	if (nLevel < 0)
	{
		ASSERT(false);
		return;
	}

	//We start at the root with level zero
	// and traverse the tree in a depth-first manner.
	HTREEITEM hItem = GetNextItem(NULL,TVGN_ROOT);
	bool bLookForParent(false);
	int currLevel = 0;

	while (currLevel >= 0 && hItem)
	{
		if ((currLevel <= nLevel) && !bLookForParent)
		{
			//Expand this item, if it has children
			//Furthermore, go down.
			if (ItemHasChildren(hItem) && ShouldBeExpanded(hItem))
			{
				Expand(hItem,TVE_EXPAND);
				hItem = GetChildItem(hItem);
				currLevel++;
				continue;
			}
		}
		else
		{
			//We reached the max level or are looking explicitly for a parent
			hItem = GetParentItem(hItem);
			--currLevel;
			bLookForParent = false;
		}

		//Current item has no children or is a parent that we already visited/expanded.
		//So we're looking for its next sibling.
		//If it does not exist, we go up in the tree.
		HTREEITEM hTemp = GetNextSiblingItem(hItem);
		if (hTemp)
		{
			hItem = hTemp;
		}
		else
		{
			bLookForParent = true;
		}
	}
}

HTREEITEM NavigatorTreeCtrl::GetNextExpandedItem(HTREEITEM hItem,BOOL bInclude /*= FALSE*/) const
{
	HTREEITEM hFound = hItem;

	do
	{
		if (!bInclude)
		{
			if (ItemHasChildren(hFound))
			{
				//Go to child
				hFound = GetChildItem(hFound);
			}
			else
			{
				//Go to sibling
				HTREEITEM hCurItem = hFound;
				hFound = GetNextSiblingItem(hCurItem);

				//Go to parent, and then their sibling
				if (!hFound)
				{
					do
					{
						hFound = hCurItem = GetParentItem(hCurItem);
						if (!hFound) break; //We are back to the root
					}
					while ((hFound = GetNextSiblingItem(hFound)) == NULL);
				}
			}
		}
		else
		{
			bInclude = FALSE;
		}
	}
	while (hFound && !(GetItemState(hFound,TVIS_EXPANDED) & TVIS_EXPANDED));

	return hFound;
}

int NavigatorTreeCtrl::OnCreate(LPCREATESTRUCT lpCreateStruct)
{
	if (CTreeCtrl::OnCreate(lpCreateStruct) == -1)
		return -1;

	// set font
	UpdateFont();

	// modify list ctrl
	SetImageLists();

	m_bFirstTime = FALSE;

	MapKeyStateToFormat(0,CLaTeXProject::FormatRef);
	MapKeyStateToFormat(MK_CONTROL,CLaTeXProject::FormatPageRef);
	MapKeyStateToFormat(MK_SHIFT,CLaTeXProject::FormatLabel);

	MapKeyStateToMessage(0,ID_ITEM_INSERT_REF);
	MapKeyStateToMessage(MK_CONTROL,ID_ITEM_INSERT_PAGEREF);
	MapKeyStateToMessage(MK_SHIFT,ID_ITEM_INSERT_LABEL);

	EnableDragDrop();

	return 0;
}

void NavigatorTreeCtrl::OnSelChanged(NMHDR* pNMHDR,LRESULT* pResult)
{
	UpdateProjectSelection(reinterpret_cast<NM_TREEVIEW*>(pNMHDR)->itemNew.hItem);

	*pResult = 0;
}


void NavigatorTreeCtrl::OnNMSetFocus(NMHDR* /*pNMHDR*/, LRESULT* pResult)
{
	//Another view might have been active before. From now on, the commands shall work on our selection.
	UpdateProjectSelection(GetSelectedItem());

	*pResult = 0;
}


void NavigatorTreeCtrl::UpdateProjectSelection(HTREEITEM hItem)
{
	CLaTeXProject* pProject = GetProject();
	if (!pProject || !hItem) return;

	std::vector<int> ItemIndices;
	if (!IsFolder(hItem)) ItemIndices.push_back(static_cast<int>(GetItemIndex(hItem)));

	pProject->SetSelectedStructureItems(ItemIndices);
}


void NavigatorTreeCtrl::UpdateFont()
{
	m_font.DeleteObject();
	m_font.CreateFontIndirect(&CConfiguration::GetInstance()->m_fontNavigator);
	SetFont(&m_font);
}

void NavigatorTreeCtrl::OnSysColorChange()
{
	CTreeCtrl::OnSysColorChange();
	UpdateFont();
}

void NavigatorTreeCtrl::Clear(void)
{
	// No animation
	SetRedraw(FALSE);
	DeleteAllItems();
	SetRedraw();
	Invalidate();
}

bool NavigatorTreeCtrl::IsFolder(HTREEITEM item) const
{
	bool result = GetParentItem(item) == 0;

	if (!result)
	{
		int image, selected;
		GetItemImage(item,image,selected);

		result = image == 14; // image for the (closed) folder
	}

	return result;
}

void NavigatorTreeCtrl::OnLButtonDblClk(UINT nFlags, CPoint point)
{
	UINT flags = 0;

	HTREEITEM item = HitTest(point, &flags);

	if (item && (flags & TVHT_ONITEM))
	{
		if (!IsFolder(item))
		{
			GotoItem(item);
		}
		else
		{
			//Calling the base class causes parents to collapse/expand.
			// We want that behavior for folders, but not for structure items (like sections)
			__super::OnLButtonDblClk(nFlags, point);
		}
	}
}

void NavigatorTreeCtrl::OnDestroy()
{
	if (IsDragDropEnabled())
		EnableDragDrop(false);

	if (IsAttached())
		GetProject()->RemoveView(this);

	CTreeCtrl::OnDestroy();
}

void NavigatorTreeCtrl::ShowContextMenu(CPoint &point)
{
	// handle only if generated by key (context menu key on win95 keyboard)
	// (mouse is handled by OnRButtonDown() -- problems with messages from CCJTabCtrlBar!)
	if (point.x == -1 && point.y == -1)
	{
		HTREEITEM hItem = GetSelectedItem();
		CRect rect;

		if (hItem && GetItemRect(hItem,rect,TRUE))
		{
			ClientToScreen(rect);
			UpdateProjectSelection(hItem);
			theApp.GetContextMenuManager()->ShowPopupMenu(IDR_POPUP_ITEM,rect.right,rect.bottom,this);
		}
	}
	else {
		CPoint pt = point;
		ScreenToClient(&pt);
		HTREEITEM hItem = HitTest(pt);

		if (hItem)
		{
			SelectItem(hItem);
			UpdateProjectSelection(hItem);
			theApp.GetContextMenuManager()->ShowPopupMenu(IDR_POPUP_ITEM,point.x,point.y,this);
		}
		else
			theApp.m_pMainWnd->SendMessage(AFX_WM_TOOLBARMENU, 0,MAKELPARAM(point.x,point.y));
	}
}

void NavigatorTreeCtrl::OnContextMenu(CWnd* /*pWnd*/, CPoint point)
{
	ShowContextMenu(point);
}

void NavigatorTreeCtrl::EnableDragDrop( bool enable /*= true*/ )
{
	if (enable != IsDragDropEnabled())
	{
		if (enable)
			ModifyStyle(TVS_DISABLEDRAGDROP,0);
		else
		{
			ModifyStyle(0,TVS_DISABLEDRAGDROP);
		}
	}
}

bool NavigatorTreeCtrl::IsDragDropEnabled() const
{
	return (GetStyle() & TVS_DISABLEDRAGDROP) != TVS_DISABLEDRAGDROP;
}

BOOL NavigatorTreeCtrl::PreTranslateMessage(MSG* pMsg)
{
	BOOL handled = FALSE;

	if (pMsg->hwnd == m_hWnd && pMsg->message == WM_KEYDOWN)
	{
		handled = TRUE;

		switch (pMsg->wParam)
		{
			case VK_RETURN:
				OnEnter();
				break;
			case VK_SPACE:
				OnContextMenu(this,CPoint(-1,-1));
				break;
			default:
				handled = FALSE;
		}
	}

	if (!handled)
		handled = CTreeCtrl::PreTranslateMessage(pMsg);

	return handled;
}

void NavigatorTreeCtrl::GotoItem()
{
	// SendMessage doesn't work here: the focus will not be given up
	AfxGetMainWnd()->PostMessage(WM_COMMAND,ID_ITEM_GOTO);
}

void NavigatorTreeCtrl::GotoItem( HTREEITEM /*item*/ )
{
	GotoItem();
}

void NavigatorTreeCtrl::OnTvnBeginDrag(NMHDR *pNMHDR, LRESULT *pResult)
{
	LPNMTREEVIEW pNMTreeView = reinterpret_cast<LPNMTREEVIEW>(pNMHDR);
	HTREEITEM item = pNMTreeView->itemNew.hItem;

	DWORD flags;

	if (!IsFolder(item))
	{
		flags = DROPEFFECT_COPY;
		StructureItemContainer::size_type pos = GetItemIndex(item);

		if (pos < GetProject()->GetStructureItems().size())
			SetDraggedItems(StructureItemContainer(1, GetProject()->GetStructureItems()[pos]));
	}
	else
	{
		flags = DROPEFFECT_NONE;
		SetDraggedItems(StructureItemContainer());
	}

	DWORD result;
	DoDragDrop(flags, &result);

	*pResult = 0;
}

CLaTeXProject * NavigatorTreeCtrl::GetProject() const
{
	return static_cast<CLaTeXProject*>(CProjectView::GetProject());
}

void NavigatorTreeCtrl::OnEnter()
{
	GotoItem(GetSelectedItem());
}

bool NavigatorTreeCtrl::ShouldBeExpanded( HTREEITEM /*item*/ ) const
{
	return true;
}

void NavigatorTreeCtrl::SetImageLists()
{
	SetImageList(&m_images, TVSIL_NORMAL);
	SetImageList(&m_images, TVSIL_STATE);
}

std::size_t NavigatorTreeCtrl::GetItemIndex(HTREEITEM hItem) const
{
	return static_cast<std::size_t>(GetItemData(hItem));
}
