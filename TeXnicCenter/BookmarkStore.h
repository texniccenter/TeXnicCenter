#pragma once

#include <functional>
#include <map>
#include <memory>
#include <vector>

class CIniFile;


///Identifies a bookmark for the lifetime of a BookmarkStore.
///Identifiers are never written to disk; 0 is not a valid identifier.
typedef unsigned int BookmarkId;


/**
@brief An open document that shows the bookmarks of its file as editor markers.

While a file is attached to the store, the store passes every change of the file's
bookmarks on to this interface, and asks it for the live line of a bookmark,
i.e., its line in the possibly unsaved text. See DocumentBookmarks.
*/
class IBookmarkLiveSource
{
//Construction / Deconstruction
public:
	virtual ~IBookmarkLiveSource() {}

//Methods
public:
	///Returns the live line of the bookmark, or -1 if unknown.
	virtual int GetLiveLine(BookmarkId Id) const = 0;

	///The bookmark has been added on the given line: we show it.
	virtual void OnBookmarkAdded(BookmarkId Id, int Line) = 0;

	///The bookmark is about to be removed: we stop showing it.
	virtual void OnBookmarkRemoved(BookmarkId Id) = 0;

	///The bookmark has been renamed.
	virtual void OnBookmarkRenamed(BookmarkId Id) = 0;

	///The store is being destroyed and forgets this source.
	virtual void OnStoreDestroyed() = 0;
};


/**
@brief Holds the bookmarks of all files of a project.

All changes of bookmarks go through this class, whether the file is open or not.

We identify files by their path relative to the project directory (the key),
such that a project can be moved on disk. Keys are compared without regard to case.

Each bookmark has a saved line, i.e., its line in the file as it was saved the last time,
and a snippet of the text of this line and of the next line. The snippets allow us
to find the line again after the file has been changed elsewhere.
*/
class BookmarkStore
{
//Types
public:
	///Maximum length of a bookmark name.
	static const int MaxNameLength = 256;

	///Maximum length of the text snippets.
	static const int MaxSnippetLength = 64;

	struct Bookmark
	{
		BookmarkId Id;
		int SavedLine;
		CString Name;
		CString Text;
		CString NextText;
	};

	enum EventKind
	{
		///The bookmark has been added.
		Added,
		///The bookmark has been removed.
		Removed,
		///The name or the line of the bookmark has changed.
		Changed,
		///The bookmarks of the file have changed as a whole, e.g., their lines when the file was closed.
		///An empty key means all files.
		FileReset
	};

	struct Event
	{
		EventKind Kind;
		///The bookmark; 0 for FileReset.
		BookmarkId Id;
		///The key of the file.
		CString Key;
	};

	typedef std::function<void(const Event&)> HandlerType;

private:
	typedef std::map<int, HandlerType> HandlerContainerType;

public:
	///Unsubscribes from the store when destroyed or reset. Outliving the store is safe.
	class Connection
	{
	//Construction / Deconstruction
	public:
		Connection();
		Connection(const std::weak_ptr<HandlerContainerType>& NewHandlers, int NewToken);
		Connection(Connection&& Other);
		Connection& operator=(Connection&& Other);
		~Connection();

	private:
		Connection(const Connection&);
		Connection& operator=(const Connection&);

	//Methods
	public:
		///Unsubscribes.
		void Reset();

	//Attributes
	private:
		std::weak_ptr<HandlerContainerType> Handlers;
		int Token;
	};

//Construction / Deconstruction
public:
	BookmarkStore();
	~BookmarkStore();

private:
	BookmarkStore(const BookmarkStore&);
	BookmarkStore& operator=(const BookmarkStore&);

//Methods
public:
	///Returns the key of the file with the given absolute path, i.e., its path relative to the project directory.
	///Without a project, we return the path unchanged.
	CString ToKey(const CString& Path) const;

	///Returns the absolute path of the file with the given key.
	///Without a project, we return the key unchanged.
	CString ToAbsolute(const CString& Key) const;

	///Calls the handler on every change of the bookmarks.
	Connection Subscribe(const HandlerType& Handler);

	#pragma region Queries

	///Returns the keys of all files that have bookmarks.
	const std::vector<CString> GetFiles() const;

	///Returns all bookmarks, ordered by file.
	const std::vector<BookmarkId> GetAll() const;

	///Returns the bookmarks of the file.
	const std::vector<BookmarkId> GetBookmarks(const CString& Key) const;

	///Returns the bookmark, or NULL if there is none.
	const Bookmark* Find(BookmarkId Id) const;

	///Returns the key of the file of the bookmark, or an empty string.
	const CString GetKey(BookmarkId Id) const;

	/**
	@brief Returns the current line of the bookmark.

	This is the live line if the file is attached, otherwise the saved line.
	Returns -1 if there is no such bookmark.
	*/
	int GetLine(BookmarkId Id) const;

	///Returns the bookmark of the file on the given current line, or 0.
	BookmarkId FindAtLine(const CString& Key, int Line) const;

	///Returns the bookmarks whose name contains the pattern.
	const std::vector<BookmarkId> FindByName(const CString& Pattern) const;

	/**
	@brief Returns the bookmark that follows the given position, or 0 if there are no bookmarks.

	Bookmarks are ordered by the keys of their files, without regard to case, and then by their current lines,
	as in the Bookmarks view. After the last bookmark, we wrap around to the first one.
	An empty key is a position before all bookmarks.

	@param Line The current line.
	*/
	BookmarkId GetNext(const CString& Key, int Line) const;

	///Returns the bookmark that precedes the given position, or 0 if there are no bookmarks.
	///Before the first bookmark, we wrap around to the last one. See GetNext().
	BookmarkId GetPrevious(const CString& Key, int Line) const;

	#pragma endregion

	#pragma region Changes

	/**
	@brief Adds a bookmark to the file.

	A bookmark on the same line is removed first: there is only one bookmark per line.

	@param Line The current line.
	@return The identifier of the new bookmark.
	*/
	BookmarkId Add(const CString& Key, int Line, const CString& Name);

	void Remove(BookmarkId Id);
	void RemoveAll(const CString& Key);
	void Rename(BookmarkId Id, const CString& Name);

	#pragma endregion

	#pragma region Interface for open documents

	///Attaches the open document to the file.
	void Attach(const CString& Key, IBookmarkLiveSource* Source);

	///Detaches the open document from the file. The bookmarks fall back to their saved lines.
	void Detach(const CString& Key, IBookmarkLiveSource* Source);

	///Moves the bookmarks of a file to another file, whose bookmarks are removed first.
	///An attached source moves along.
	void Rekey(const CString& From, const CString& To);

	///Sets the saved line and the snippets of the bookmark.
	void SetSavedState(BookmarkId Id, int Line, const CString& Text, const CString& NextText);

	///Notifies the subscribers that the live line of the bookmark has changed.
	void NotifyLineChanged(BookmarkId Id);

	#pragma endregion

	#pragma region Persistence

	/**
	@brief Writes the bookmarks to a section of the ini file.

	We write one value per bookmark: path, line, name, text and next text, separated by tabs.
	A tab cannot occur in any of these: file names cannot contain control characters,
	and we replace them in names and snippets.
	*/
	void Write(CIniFile& Ini, LPCTSTR Section) const;

	///Replaces the bookmarks by the ones in the section of the ini file. Malformed records are skipped.
	void Read(const CIniFile& Ini, LPCTSTR Section);

	#pragma endregion

	///Replaces control characters by spaces and limits the length.
	static const CString Sanitize(const CString& Text, int MaxLength);

	///Names of the bookmarks that delimit the text of the preview contain this text.
	///The user may rename or remove these bookmarks.
	static const LPCTSTR PreviewNamePattern;
	static const LPCTSTR PreviewStartName;
	static const LPCTSTR PreviewEndName;

	///Whether this is the name of a preview bookmark.
	static bool IsPreviewName(const CString& Name);

private:
	Bookmark* FindBookmark(BookmarkId Id, CString* pKey = NULL);
	BookmarkId FindNeighbor(const CString& Key, int Line, bool bForward) const;
	IBookmarkLiveSource* GetSource(const CString& Key) const;
	void Notify(EventKind Kind, BookmarkId Id, const CString& Key) const;

//Types
private:
	struct KeyLess
	{
		bool operator()(const CString& A, const CString& B) const
		{
			return A.CompareNoCase(B) < 0;
		}
	};

	typedef std::vector<Bookmark> BookmarkContainerType;
	typedef std::map<CString, BookmarkContainerType, KeyLess> FileContainerType;
	typedef std::map<CString, IBookmarkLiveSource*, KeyLess> SourceContainerType;

//Attributes
private:
	///The bookmarks of each file.
	FileContainerType Files;

	///The open documents attached to their files.
	SourceContainerType Sources;

	BookmarkId NextId;

	///Shared with the connections, which may outlive us.
	std::shared_ptr<HandlerContainerType> Handlers;

	int NextToken;
};
