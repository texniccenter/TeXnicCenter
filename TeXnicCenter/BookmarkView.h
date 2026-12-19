#pragma once

#include "BookmarkStore.h"
#include "ProjectView.h"
#include "SortListCtrl.h"
#include "WorkspacePaneBase.h"

/**
 * @brief Represents a view that displays all the bookmarks within a project.
 *
 * Each row stores only the identifier of its bookmark; everything shown is
 * read from the project's \ref BookmarkStore.
 */
class BookmarkView :
	public WorkspacePaneBase,
	public CProjectView
{
	DECLARE_DYNAMIC(BookmarkView)
public:
	BookmarkView();
	virtual ~BookmarkView();

	void Clear();
	BOOL PreTranslateMessage(MSG* msg);

protected:
	DECLARE_MESSAGE_MAP()

	afx_msg int OnCreate(LPCREATESTRUCT lpCreateStruct);
	afx_msg void OnSize(UINT nType, int cx, int cy);
	void OnOpeningProject();
	void OnClosingProject();
	void OnNMDblClk(NMHDR* hdr, LRESULT*);
	void OnLvnEndEditLabel(NMHDR* hdr, LRESULT* result);
	void OnLvnKeyDown(NMHDR* hdr, LRESULT*);
	afx_msg void OnSetFocus(CWnd* pOldWnd);

private:
	/// Returns the store of the project, or NULL.
	BookmarkStore* GetStore() const;
	void Populate();
	void OnStoreEvent(const BookmarkStore::Event& e);
	/// Updates the rows of the file \a key: removes the ones of bookmarks that
	/// are gone, updates the others and adds the missing ones.
	void RefreshFile(const CString& key);
	void InsertRow(BookmarkId id);
	void UpdateRow(int index);
	/// Returns the name shown for bookmark \a id.
	const CString GetDisplayName(BookmarkId id) const;
	/// Returns the row of bookmark \a id, or -1.
	int FindRow(BookmarkId id) const;
	BookmarkId GetRowId(int index) const;
	void RemoveSelected();
	void OpenSelected();
	int CompareName(LPARAM l1, LPARAM l2) const;
	int CompareFile(LPARAM l1, LPARAM l2) const;
	int CompareLine(LPARAM l1, LPARAM l2) const;

	SortListCtrl list_view_;
	BookmarkStore::Connection connection_;
};
