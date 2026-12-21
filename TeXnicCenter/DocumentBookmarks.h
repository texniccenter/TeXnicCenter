#pragma once

#include <map>
#include <set>
#include <vector>

#include "BookmarkStore.h"

class CodeDocument;


/** Shows the bookmarks of an open CodeDocument as editor markers
	and connects them to the BookmarkStore of the project.

	While the document is attached, the editor markers carry the live lines of the bookmarks.
	The saved lines in the store change only when the document is saved (CheckIn).
	Hence, closing a document without saving keeps bookmark positions that match the file on disk.

	Without a project, or for a document that has never been saved, bookmarks are plain editor markers.
	They become bookmarks of the store as soon as the document is attached.
*/
class DocumentBookmarks : public IBookmarkLiveSource
{
//Construction / Deconstruction
public:
	explicit DocumentBookmarks(CodeDocument& TheDocument);
	~DocumentBookmarks();

private:
	DocumentBookmarks(const DocumentBookmarks&);
	DocumentBookmarks& operator=(const DocumentBookmarks&);

//Methods
public:
	/** Attaches the document to the store of the current project.

		We place the bookmarks of the file on the lines that match their text best,
		and we name unnamed bookmarks. Existing plain markers become bookmarks.

		@param Path The absolute path of the document's file.
	*/
	void Attach(const CString& Path);

	///Detaches the document from the store and removes its markers.
	void Detach();

	bool IsAttached() const;

	///Returns the key of our file in the store, or an empty string if we are not attached.
	const CString& GetKey() const;

	/** The document has been saved: the live lines become the saved lines.

		@param Path The absolute path of the saved file. If it differs from the current one,
		the bookmarks move along (Save As).
	*/
	void CheckIn(const CString& Path);

	///Bookmarks added since the last save have no saved line in the file: their live lines become their saved lines.
	///Called on detaching, and before the project writes its session while the document is open.
	void KeepUnsavedPositions();

	///Lines have been inserted or deleted: markers might have moved, merged, or vanished.
	void OnLinesChanged();

	///Adds a bookmark on the line, or removes the one on the line.
	void Toggle(int Line);

	///Adds a bookmark on the line, replacing a bookmark on that line.
	///Without a name, the bookmark is named after the text of the line.
	void Add(int Line, LPCTSTR Name = NULL);

	///Returns the mask of the markers of bookmarks.
	static int GetMarkerMask();

	#pragma region Text helpers

	///Normalizes a line for matching: control characters become spaces, runs of spaces become one,
	///the text is trimmed and limited in length.
	static const CString NormalizeSnippet(const CString& LineText);

	///Turns the text of a line into a bookmark name: \ / { } [ ] ( ) and control characters become spaces,
	///runs of spaces become one, and the text is trimmed. It is not limited in length.
	static const CString MakeName(const CString& LineText);

	///Limits the name to about 40 characters at a word boundary.
	static const CString ShortenName(const CString& Name);

	///Returns the similarity of the two texts in [0, 1], based on their character trigrams (Dice coefficient).
	static double Similarity(const CString& A, const CString& B);

	#pragma endregion

private:
	#pragma region IBookmarkLiveSource

	int GetLiveLine(BookmarkId Id) const;
	void OnBookmarkAdded(BookmarkId Id, int Line);
	void OnBookmarkRemoved(BookmarkId Id);
	void OnBookmarkRenamed(BookmarkId Id);
	void OnStoreDestroyed();

	#pragma endregion

	CScintillaCtrl* GetCtrl() const;
	const CString GetLineText(int Line) const;

	///Returns the normalized text of the line, or an empty string if there is no such line.
	const CString GetSnippet(int Line) const;

	const CString SuggestName(int Line) const;
	int GetMarkerType(BookmarkId Id) const;

	///Returns the lines of the plain markers and removes them.
	const std::vector<int> TakePlainMarkers();

	///Returns the line that matches the text of the bookmark best.
	int Relocate(const BookmarkStore::Bookmark& TheBookmark, int LineCount) const;

	///Keeps one bookmark per line: a preview bookmark or the oldest one.
	void RemoveDuplicates();

	void StoreSavedState(BookmarkId Id, int Line);

//Types
private:
	struct Marker
	{
		int Handle;
		int Line;
	};

	typedef std::map<BookmarkId, Marker> MarkerContainerType;

//Attributes
private:
	CodeDocument& Document;

	///The store we are attached to, or NULL.
	BookmarkStore* pStore;

	///The key of our file in the store.
	CString Key;

	///The editor markers of the bookmarks, with their live lines.
	MarkerContainerType Markers;

	///Bookmarks added since the document has been saved the last time.
	std::set<BookmarkId> Unsaved;
};
