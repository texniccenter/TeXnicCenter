// BookmarkView.cpp : implementation file
//

#include "stdafx.h"

#include <functional>
#include <set>

#include "resource.h"
#include "BookmarkView.h"
#include "LatexProject.h"
#include "TeXnicCenter.h"


const UINT ListViewID = 1;

namespace
{
	enum Column
	{
		NameColumn,
		FileColumn,
		LineColumn
	};
}

// BookmarkView

IMPLEMENT_DYNAMIC(BookmarkView, WorkspacePaneBase)

BookmarkView::BookmarkView()
{
}

BookmarkView::~BookmarkView()
{
}


BEGIN_MESSAGE_MAP(BookmarkView, WorkspacePaneBase)
	ON_WM_CREATE()
	ON_WM_SIZE()
	ON_NOTIFY(NM_DBLCLK, ListViewID, &BookmarkView::OnNMDblClk)
	ON_NOTIFY(LVN_ENDLABELEDIT, ListViewID, &BookmarkView::OnLvnEndEditLabel)
	ON_NOTIFY(LVN_KEYDOWN, ListViewID, &BookmarkView::OnLvnKeyDown)
	ON_WM_SETFOCUS()
END_MESSAGE_MAP()



// BookmarkView message handlers

int BookmarkView::OnCreate(LPCREATESTRUCT lpCreateStruct)
{
	if (WorkspacePaneBase::OnCreate(lpCreateStruct) == -1)
		return -1;

	list_view_.CreateEx(WS_EX_CLIENTEDGE,WS_CHILD|WS_VISIBLE|WS_CLIPCHILDREN|WS_CLIPSIBLINGS|LVS_REPORT|LVS_EDITLABELS,
		CRect(0,0,0,0),this,ListViewID);

	const DWORD style = LVS_EX_DOUBLEBUFFER|LVS_EX_FULLROWSELECT;
	list_view_.SetExtendedStyle(style);

	list_view_.InsertColumn(NameColumn,CString(MAKEINTRESOURCE(IDS_BOOKMARK)),0,275);
	list_view_.InsertColumn(FileColumn,CString(MAKEINTRESOURCE(IDS_FILE)),0,125);
	list_view_.InsertColumn(LineColumn,CString(MAKEINTRESOURCE(IDS_LINE)),LVCFMT_RIGHT,50);

	using namespace std::placeholders;

	list_view_.SetColumnCompareFunction(NameColumn,std::bind(&BookmarkView::CompareName,this,_1,_2));
	list_view_.SetColumnCompareFunction(FileColumn,std::bind(&BookmarkView::CompareFile,this,_1,_2));
	list_view_.SetColumnCompareFunction(LineColumn,std::bind(&BookmarkView::CompareLine,this,_1,_2));

	// Sorted by file and line by default
	list_view_.Sort(FileColumn,true);

	::SetWindowTheme(list_view_,L"explorer",0);

	return 0;
}

void BookmarkView::OnSize(UINT nType, int cx, int cy)
{
	WorkspacePaneBase::OnSize(nType, cx, cy);
	list_view_.SetWindowPos(NULL, 0, 0, cx, cy, SWP_NOACTIVATE | SWP_NOZORDER);
}

BookmarkStore* BookmarkView::GetStore() const
{
	CLaTeXProject* p = static_cast<CLaTeXProject*>(GetProject());
	return p ? &p->GetBookmarkStore() : 0;
}

#pragma region Project

void BookmarkView::OnOpeningProject()
{
	if (BookmarkStore* store = GetStore())
		connection_ = store->Subscribe(std::bind(&BookmarkView::OnStoreEvent,this,std::placeholders::_1));

	Populate();
}

void BookmarkView::OnClosingProject()
{
	connection_.Reset();
	Clear();
}

void BookmarkView::Clear()
{
	// Called when the view is removed from the project
	connection_.Reset();

	if (list_view_.m_hWnd)
		list_view_.DeleteAllItems();
}

#pragma endregion

#pragma region Rows

void BookmarkView::Populate()
{
	if (!list_view_.m_hWnd)
		return;

	list_view_.SetRedraw(FALSE);
	list_view_.DeleteAllItems();

	if (BookmarkStore* store = GetStore()) {
		const std::vector<BookmarkId> ids = store->GetAll();

		for (std::vector<BookmarkId>::const_iterator it = ids.begin(); it != ids.end(); ++it)
			InsertRow(*it);
	}

	//InsertRow() above sorted already

	list_view_.SetRedraw(TRUE);
}

void BookmarkView::OnStoreEvent(const BookmarkStore::Event& e)
{
	if (!list_view_.m_hWnd)
		return;

	switch (e.Kind) {
		case BookmarkStore::Added:
			InsertRow(e.Id);
			break;
		case BookmarkStore::Removed:
			{
				const int index = FindRow(e.Id);

				if (index != -1)
					list_view_.DeleteItem(index);
			}
			break;
		case BookmarkStore::Changed:
			{
				const int index = FindRow(e.Id);

				if (index != -1)
					UpdateRow(index);
			}
			break;
		case BookmarkStore::FileReset:
			if (e.Key.IsEmpty())
				Populate();
			else
				RefreshFile(e.Key);
			break;
	}
}

void BookmarkView::RefreshFile(const CString& key)
{
	BookmarkStore* store = GetStore();

	if (!store)
		return;

	const std::vector<BookmarkId> ids = store->GetBookmarks(key);
	std::set<BookmarkId> missing(ids.begin(),ids.end());

	list_view_.SetRedraw(FALSE);

	for (int i = list_view_.GetItemCount() - 1; i >= 0; --i) {
		const BookmarkId id = GetRowId(i);

		if (!store->Find(id))
			list_view_.DeleteItem(i);
		else if (missing.erase(id))
			UpdateRow(i);
	}

	for (std::set<BookmarkId>::const_iterator it = missing.begin(); it != missing.end(); ++it)
		InsertRow(*it);

	list_view_.SetRedraw(TRUE);
}

void BookmarkView::InsertRow(BookmarkId id)
{
	if (FindRow(id) != -1)
		return;

	// Keeps the rows in the order the user sorted them by
	const int index = list_view_.InsertItem(LVIF_PARAM|LVIF_TEXT,
		list_view_.GetSortedInsertIndex(static_cast<LPARAM>(id)),
		_T(""),0,0,0,static_cast<LPARAM>(id));

	if (index != -1)
		UpdateRow(index);
}

void BookmarkView::UpdateRow(int index)
{
	BookmarkStore* store = GetStore();
	const BookmarkId id = GetRowId(index);
	const BookmarkStore::Bookmark* b = store ? store->Find(id) : 0;

	if (!b)
		return;

	list_view_.SetItemText(index,NameColumn,GetDisplayName(id));
	list_view_.SetItemText(index,FileColumn,store->GetKey(id));

	CString text;
	text.Format(_T("%i"),store->GetLine(id) + 1);
	list_view_.SetItemText(index,LineColumn,text);
}

const CString BookmarkView::GetDisplayName(BookmarkId id) const
{
	BookmarkStore* store = GetStore();
	const BookmarkStore::Bookmark* b = store ? store->Find(id) : 0;
	CString text;

	if (b) {
		if (!b->Name.IsEmpty())
			text = b->Name;
		else // Named when its file is opened
			text.Format(IDS_BOOKMARK_LINE_FORMAT,store->GetLine(id) + 1);
	}

	return text;
}

int BookmarkView::FindRow(BookmarkId id) const
{
	LVFINDINFO info = {LVFI_PARAM};
	info.lParam = static_cast<LPARAM>(id);

	return list_view_.FindItem(&info);
}

BookmarkId BookmarkView::GetRowId(int index) const
{
	return static_cast<BookmarkId>(list_view_.GetItemData(index));
}

int BookmarkView::CompareName(LPARAM l1, LPARAM l2) const
{
	//Compare the names of the bookmarks
	return GetDisplayName(static_cast<BookmarkId>(l1)).
		CompareNoCase(GetDisplayName(static_cast<BookmarkId>(l2)));
}

int BookmarkView::CompareFile(LPARAM l1, LPARAM l2) const
{
	//Compare the file names of the bookmarks, relative paths
	const int result = GetStore()->GetKey(static_cast<BookmarkId>(l1)).
		CompareNoCase(GetStore()->GetKey(static_cast<BookmarkId>(l2)));

	return result != 0 ? result : CompareLine(l1,l2);
}

int BookmarkView::CompareLine(LPARAM l1, LPARAM l2) const
{
	//Compare the line numbers of the bookmarks
	const int a = GetStore()->GetLine(static_cast<BookmarkId>(l1));
	const int b = GetStore()->GetLine(static_cast<BookmarkId>(l2));

	return a < b ? -1 : a > b ? 1 : 0;
}

#pragma endregion

#pragma region User actions

void BookmarkView::OpenSelected()
{
	BookmarkStore* store = GetStore();
	const int index = list_view_.GetNextItem(-1,LVNI_SELECTED|LVNI_ALL);

	if (!store || index == -1)
		return;

	const BookmarkId id = GetRowId(index);
	const CString path = store->ToAbsolute(store->GetKey(id));

	// Opening the file might move the bookmark to the line its text is on
	if (theApp.OpenLatexDocument(path) && store->Find(id))
		theApp.OpenLatexDocument(path,FALSE,store->GetLine(id) + 1);
}

void BookmarkView::RemoveSelected()
{
	BookmarkStore* store = GetStore();

	if (!store)
		return;

	std::vector<BookmarkId> ids;
	int index = -1;

	while ((index = list_view_.GetNextItem(index,LVNI_SELECTED|LVNI_ALL)) != -1)
		ids.push_back(GetRowId(index));

	list_view_.SetRedraw(FALSE);

	// Rows go away through the store's notifications
	for (std::vector<BookmarkId>::const_iterator it = ids.begin(); it != ids.end(); ++it)
		store->Remove(*it);

	list_view_.SetRedraw(TRUE);
}

void BookmarkView::OnNMDblClk(NMHDR* /*hdr*/, LRESULT*)
{
	OpenSelected();
}

void BookmarkView::OnLvnEndEditLabel(NMHDR* hdr, LRESULT* result)
{
	NMLVDISPINFO* disp = reinterpret_cast<NMLVDISPINFO*>(hdr);

	if (disp->item.pszText) {
		if (BookmarkStore* store = GetStore())
			store->Rename(GetRowId(disp->item.iItem),disp->item.pszText);
	}

	// The row shows the name the store keeps
	*result = 0;
}

void BookmarkView::OnLvnKeyDown(NMHDR* hdr, LRESULT*)
{
	NMLVKEYDOWN * key = reinterpret_cast<NMLVKEYDOWN*>(hdr);

	switch (key->wVKey) {
		case _T('A'):
			if (::GetKeyState(VK_CONTROL) >> 15 & 1) {
				list_view_.SetItemState(-1,LVIS_SELECTED,LVIS_SELECTED);
			}
			break;
		case VK_F2:
			{
				int index = list_view_.GetNextItem(-1,LVNI_SELECTED|LVNI_ALL);

				if (index != -1)
					list_view_.EditLabel(index);
			}
			break;
		case VK_DELETE:
			RemoveSelected();
			break;
	}
}

#pragma endregion

BOOL BookmarkView::PreTranslateMessage( MSG* msg )
{
	BOOL handled = msg->message == WM_KEYDOWN && (msg->hwnd == list_view_.GetSafeHwnd() && msg->wParam != VK_ESCAPE ||
		::GetParent(msg->hwnd) == list_view_.GetSafeHwnd() && msg->wParam == VK_ESCAPE);

	if (!handled)
		handled = WorkspacePaneBase::PreTranslateMessage(msg);
	else
		::DispatchMessage(msg);

	return handled;
}

void BookmarkView::OnSetFocus(CWnd* pOldWnd)
{
	__super::OnSetFocus(pOldWnd);

	list_view_.SetFocus();
}
