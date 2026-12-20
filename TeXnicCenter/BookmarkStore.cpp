#include "stdafx.h"
#include "BookmarkStore.h"
#include "LatexProject.h"
#include "TeXnicCenter.h"

#include <algorithm>
#include <utility>


namespace
{
	///Separates the fields of a stored bookmark.
	///It cannot occur in any field: file names cannot contain control characters, and we sanitize names and snippets.
	const TCHAR FieldSeparator = _T('\t');

	///Path, line, name, text, next text.
	const int FieldCount = 5;

	///Upper bound of a stored line number, 1-based.
	const int MaxStoredLine = 10000000;

	///Upper bound of a stored path.
	const int MaxPathLength = 1024;


	///Parses a decimal number of digits only, without sign or blanks, in the range [0, MaxStoredLine].
	bool ParseNumber(const CString& Text, int& Value)
	{
		//We never read more than a few digits, whatever the file says
		if (Text.IsEmpty() || Text.GetLength() > 8) return false;

		Value = 0;
		for (int i = 0; i < Text.GetLength(); ++i)
		{
			const TCHAR Ch = Text[i];
			if (Ch < _T('0') || Ch > _T('9')) return false;

			Value = Value * 10 + (Ch - _T('0'));
		}

		return Value <= MaxStoredLine;
	}

	///Parses a stored 1-based line number and returns it 0-based.
	bool ParseLine(const CString& Text, int& Line)
	{
		int Value;
		if (!ParseNumber(Text, Value) || Value < 1) return false;

		Line = Value - 1;
		return true;
	}

	///Splits the text at the field separator into exactly FieldCount fields.
	bool SplitFields(const CString& Text, CString (&Fields)[FieldCount])
	{
		int Start = 0;
		for (int i = 0; i < FieldCount; ++i)
		{
			const int End = Text.Find(FieldSeparator, Start);

			if (i < FieldCount - 1)
			{
				//Too few fields?
				if (End == -1) return false;

				Fields[i] = Text.Mid(Start, End - Start);
				Start = End + 1;
			}
			else
			{
				//Too many fields?
				if (End != -1) return false;

				Fields[i] = Text.Mid(Start);
			}
		}

		return true;
	}

	bool IsValidPath(const CString& Path)
	{
		if (Path.IsEmpty() || Path.GetLength() > MaxPathLength) return false;

		for (int i = 0; i < Path.GetLength(); ++i)
		{
			if (Path[i] < 0x20) return false;
		}

		return true;
	}
}


#pragma region Connection

BookmarkStore::Connection::Connection()
	:Token(0)
{
}

BookmarkStore::Connection::Connection(const std::weak_ptr<HandlerContainerType>& NewHandlers, int NewToken)
	:Handlers(NewHandlers)
	,Token(NewToken)
{
}

BookmarkStore::Connection::Connection(Connection&& Other)
	:Handlers(std::move(Other.Handlers))
	,Token(Other.Token)
{
	Other.Token = 0;
}

BookmarkStore::Connection& BookmarkStore::Connection::operator=(Connection&& Other)
{
	if (this != &Other)
	{
		Reset();
		Handlers = std::move(Other.Handlers);
		Token = Other.Token;
		Other.Token = 0;
	}

	return *this;
}

BookmarkStore::Connection::~Connection()
{
	Reset();
}

void BookmarkStore::Connection::Reset()
{
	//The store might be gone already
	if (std::shared_ptr<HandlerContainerType> pHandlers = Handlers.lock())
	{
		pHandlers->erase(Token);
	}

	Handlers.reset();
	Token = 0;
}

#pragma endregion


BookmarkStore::BookmarkStore()
	:NextId(1)
	,Handlers(std::make_shared<HandlerContainerType>())
	,NextToken(1)
{
}

BookmarkStore::~BookmarkStore()
{
	//Copy, since a source detaches itself
	const SourceContainerType OldSources(Sources);
	Sources.clear();

	for (SourceContainerType::const_iterator it = OldSources.begin(); it != OldSources.end(); ++it)
	{
		it->second->OnStoreDestroyed();
	}
}

CString BookmarkStore::ToKey(const CString& Path) const
{
	CLaTeXProject* pProject = theApp.GetProject();
	if (!pProject) return Path;

	return CPathTool::GetRelativePath(pProject->GetDirectory(), Path, TRUE, FALSE);
}

CString BookmarkStore::ToAbsolute(const CString& Key) const
{
	CLaTeXProject* pProject = theApp.GetProject();
	if (!pProject) return Key;

	return CPathTool::GetAbsolutePath(pProject->GetDirectory(), Key, true);
}

BookmarkStore::Connection BookmarkStore::Subscribe(const HandlerType& Handler)
{
	const int NewToken = NextToken++;
	(*Handlers)[NewToken] = Handler;

	return Connection(Handlers, NewToken);
}


#pragma region Queries

const std::vector<CString> BookmarkStore::GetFiles() const
{
	std::vector<CString> Result;
	for (FileContainerType::const_iterator it = Files.begin(); it != Files.end(); ++it)
	{
		Result.push_back(it->first);
	}

	return Result;
}

const std::vector<BookmarkId> BookmarkStore::GetAll() const
{
	std::vector<BookmarkId> Result;
	for (FileContainerType::const_iterator it = Files.begin(); it != Files.end(); ++it)
	{
		for (BookmarkContainerType::const_iterator b = it->second.begin(); b != it->second.end(); ++b)
		{
			Result.push_back(b->Id);
		}
	}

	return Result;
}

const std::vector<BookmarkId> BookmarkStore::GetBookmarks(const CString& Key) const
{
	std::vector<BookmarkId> Result;

	FileContainerType::const_iterator it = Files.find(Key);
	if (it != Files.end())
	{
		for (BookmarkContainerType::const_iterator b = it->second.begin(); b != it->second.end(); ++b)
		{
			Result.push_back(b->Id);
		}
	}

	return Result;
}

const BookmarkStore::Bookmark* BookmarkStore::Find(BookmarkId Id) const
{
	return const_cast<BookmarkStore*>(this)->FindBookmark(Id);
}

BookmarkStore::Bookmark* BookmarkStore::FindBookmark(BookmarkId Id, CString* pKey)
{
	for (FileContainerType::iterator it = Files.begin(); it != Files.end(); ++it)
	{
		for (BookmarkContainerType::iterator b = it->second.begin(); b != it->second.end(); ++b)
		{
			if (b->Id == Id)
			{
				if (pKey) *pKey = it->first;
				return &*b;
			}
		}
	}

	return NULL;
}

const CString BookmarkStore::GetKey(BookmarkId Id) const
{
	CString Key;
	const_cast<BookmarkStore*>(this)->FindBookmark(Id, &Key);

	return Key;
}

int BookmarkStore::GetLine(BookmarkId Id) const
{
	CString Key;
	const Bookmark* pBookmark = const_cast<BookmarkStore*>(this)->FindBookmark(Id, &Key);
	if (!pBookmark) return -1;

	//An open document knows where the bookmark is in the unsaved text
	if (IBookmarkLiveSource* pSource = GetSource(Key))
	{
		const int Line = pSource->GetLiveLine(Id);
		if (Line >= 0) return Line;
	}

	return pBookmark->SavedLine;
}

BookmarkId BookmarkStore::FindAtLine(const CString& Key, int Line) const
{
	FileContainerType::const_iterator it = Files.find(Key);
	if (it != Files.end())
	{
		for (BookmarkContainerType::const_iterator b = it->second.begin(); b != it->second.end(); ++b)
		{
			if (GetLine(b->Id) == Line) return b->Id;
		}
	}

	return 0;
}

const std::vector<BookmarkId> BookmarkStore::FindByName(const CString& Pattern) const
{
	std::vector<BookmarkId> Result;
	for (FileContainerType::const_iterator it = Files.begin(); it != Files.end(); ++it)
	{
		for (BookmarkContainerType::const_iterator b = it->second.begin(); b != it->second.end(); ++b)
		{
			if (b->Name.Find(Pattern) >= 0) Result.push_back(b->Id);
		}
	}

	return Result;
}

BookmarkId BookmarkStore::GetNext(const CString& Key, int Line) const
{
	return FindNeighbor(Key, Line, true);
}

BookmarkId BookmarkStore::GetPrevious(const CString& Key, int Line) const
{
	return FindNeighbor(Key, Line, false);
}

BookmarkId BookmarkStore::FindNeighbor(const CString& Key, int Line, bool bForward) const
{
	BookmarkId First = 0;
	BookmarkId Last = 0;
	BookmarkId Result = 0;

	//The files are ordered by their keys, without regard to case
	for (FileContainerType::const_iterator it = Files.begin(); it != Files.end(); ++it)
	{
		//Order the bookmarks of the file by their current lines
		std::vector<std::pair<int, BookmarkId> > Lines;
		for (BookmarkContainerType::const_iterator b = it->second.begin(); b != it->second.end(); ++b)
		{
			Lines.push_back(std::make_pair(GetLine(b->Id), b->Id));
		}

		std::sort(Lines.begin(), Lines.end());

		const int KeyOrder = it->first.CompareNoCase(Key);

		for (std::vector<std::pair<int, BookmarkId> >::const_iterator l = Lines.begin(); l != Lines.end(); ++l)
		{
			if (!First) First = l->second;
			Last = l->second;

			const bool bAfter = (KeyOrder > 0) || (KeyOrder == 0 && l->first > Line);
			const bool bBefore = (KeyOrder < 0) || (KeyOrder == 0 && l->first < Line);

			if (bForward && bAfter && !Result) Result = l->second;
			if (!bForward && bBefore) Result = l->second;
		}
	}

	//Wrap around
	if (!Result) Result = bForward ? First : Last;

	return Result;
}

#pragma endregion


#pragma region Changes

BookmarkId BookmarkStore::Add(const CString& Key, int Line, const CString& Name)
{
	ASSERT(Line >= 0);

	//One bookmark per line
	if (const BookmarkId Existing = FindAtLine(Key, Line)) Remove(Existing);

	Bookmark NewBookmark;
	NewBookmark.Id = NextId++;
	NewBookmark.SavedLine = Line;
	NewBookmark.Name = Sanitize(Name, MaxNameLength);
	Files[Key].push_back(NewBookmark);

	if (IBookmarkLiveSource* pSource = GetSource(Key)) pSource->OnBookmarkAdded(NewBookmark.Id, Line);

	Notify(Added, NewBookmark.Id, Key);

	return NewBookmark.Id;
}

void BookmarkStore::Remove(BookmarkId Id)
{
	CString Key;
	if (!FindBookmark(Id, &Key)) return;

	if (IBookmarkLiveSource* pSource = GetSource(Key)) pSource->OnBookmarkRemoved(Id);

	//We look it up again: the source must not, but might have changed the container
	FileContainerType::iterator it = Files.find(Key);
	if (it != Files.end())
	{
		BookmarkContainerType& Bookmarks = it->second;
		for (BookmarkContainerType::iterator b = Bookmarks.begin(); b != Bookmarks.end(); ++b)
		{
			if (b->Id == Id)
			{
				Bookmarks.erase(b);
				break;
			}
		}

		if (Bookmarks.empty()) Files.erase(it);
	}

	Notify(Removed, Id, Key);
}

void BookmarkStore::RemoveAll(const CString& Key)
{
	const std::vector<BookmarkId> Ids = GetBookmarks(Key);
	for (std::vector<BookmarkId>::const_iterator it = Ids.begin(); it != Ids.end(); ++it)
	{
		Remove(*it);
	}
}

void BookmarkStore::Rename(BookmarkId Id, const CString& Name)
{
	CString Key;
	Bookmark* pBookmark = FindBookmark(Id, &Key);
	if (!pBookmark) return;

	const CString NewName = Sanitize(Name, MaxNameLength);
	if (NewName == pBookmark->Name) return;

	pBookmark->Name = NewName;

	if (IBookmarkLiveSource* pSource = GetSource(Key)) pSource->OnBookmarkRenamed(Id);

	Notify(Changed, Id, Key);
}

#pragma endregion


#pragma region Interface for open documents

void BookmarkStore::Attach(const CString& Key, IBookmarkLiveSource* Source)
{
	ASSERT(Source);
	ASSERT(!GetSource(Key) || GetSource(Key) == Source);

	Sources[Key] = Source;

	//The lines are the live ones now
	Notify(FileReset, 0, Key);
}

void BookmarkStore::Detach(const CString& Key, IBookmarkLiveSource* Source)
{
	SourceContainerType::iterator it = Sources.find(Key);
	if (it != Sources.end() && it->second == Source)
	{
		Sources.erase(it);

		//The lines fall back to the saved ones
		Notify(FileReset, 0, Key);
	}
}

void BookmarkStore::Rekey(const CString& From, const CString& To)
{
	if (From.CompareNoCase(To) == 0) return;

	//The bookmarks of the target belong to a file that has been overwritten
	RemoveAll(To);

	FileContainerType::iterator it = Files.find(From);
	if (it != Files.end())
	{
		BookmarkContainerType Bookmarks;
		Bookmarks.swap(it->second);
		Files.erase(it);
		Files[To].swap(Bookmarks);
	}

	SourceContainerType::iterator s = Sources.find(From);
	if (s != Sources.end())
	{
		IBookmarkLiveSource* pSource = s->second;
		Sources.erase(s);
		Sources[To] = pSource;
	}

	Notify(FileReset, 0, From);
	Notify(FileReset, 0, To);
}

void BookmarkStore::SetSavedState(BookmarkId Id, int Line, const CString& Text, const CString& NextText)
{
	if (Bookmark* pBookmark = FindBookmark(Id))
	{
		ASSERT(Line >= 0);
		pBookmark->SavedLine = Line;
		pBookmark->Text = Sanitize(Text, MaxSnippetLength);
		pBookmark->NextText = Sanitize(NextText, MaxSnippetLength);
	}
}

void BookmarkStore::NotifyLineChanged(BookmarkId Id)
{
	CString Key;
	if (FindBookmark(Id, &Key)) Notify(Changed, Id, Key);
}

IBookmarkLiveSource* BookmarkStore::GetSource(const CString& Key) const
{
	SourceContainerType::const_iterator it = Sources.find(Key);
	return (it != Sources.end()) ? it->second : NULL;
}

void BookmarkStore::Notify(EventKind Kind, BookmarkId Id, const CString& Key) const
{
	Event NewEvent;
	NewEvent.Kind = Kind;
	NewEvent.Id = Id;
	NewEvent.Key = Key;

	//Copy, since a handler might subscribe or unsubscribe
	const HandlerContainerType CurrentHandlers(*Handlers);

	for (HandlerContainerType::const_iterator it = CurrentHandlers.begin(); it != CurrentHandlers.end(); ++it)
	{
		it->second(NewEvent);
	}
}

#pragma endregion


#pragma region Persistence

void BookmarkStore::Write(CIniFile& Ini, LPCTSTR Section) const
{
	int Index = 0;
	CString ValueName, Value;

	for (FileContainerType::const_iterator it = Files.begin(); it != Files.end(); ++it)
	{
		for (BookmarkContainerType::const_iterator b = it->second.begin(); b != it->second.end(); ++b)
		{
			ASSERT(b->SavedLine >= 0);

			//The value names are just counters, the path is part of the value.
			// This way, a path may contain any character the ini file cannot handle in a value name, e.g., '='.
			ValueName.Format(_T("%d"), Index++);
			Value.Format(_T("%s%c%d%c%s%c%s%c%s"),
						 static_cast<LPCTSTR>(it->first), FieldSeparator,
						 b->SavedLine + 1, FieldSeparator,
						 static_cast<LPCTSTR>(b->Name), FieldSeparator,
						 static_cast<LPCTSTR>(b->Text), FieldSeparator,
						 static_cast<LPCTSTR>(b->NextText));

			Ini.SetValue(Section, ValueName, Value);
		}
	}
}

void BookmarkStore::Read(const CIniFile& Ini, LPCTSTR Section)
{
	Files.clear();

	typedef std::multimap<CString, CString> ValueContainerType;
	ValueContainerType Values;

	if (Ini.GetValues(Section, Values))
	{
		//The value names are counters. We read the records in their numeric order,
		// since the multimap orders them as strings.
		std::map<int, const CString*> Ordered;
		std::vector<const CString*> Unordered;

		for (ValueContainerType::const_iterator it = Values.begin(); it != Values.end(); ++it)
		{
			int Index;
			if (ParseNumber(it->first, Index))
			{
				Ordered.insert(std::make_pair(Index, &it->second));
			}
			else
			{
				Unordered.push_back(&it->second);
			}
		}

		std::vector<const CString*> Records;
		for (std::map<int, const CString*>::const_iterator it = Ordered.begin(); it != Ordered.end(); ++it)
		{
			Records.push_back(it->second);
		}
		Records.insert(Records.end(), Unordered.begin(), Unordered.end());

		CString Fields[FieldCount];
		int Line;

		for (std::vector<const CString*>::const_iterator it = Records.begin(); it != Records.end(); ++it)
		{
			//Skip malformed records
			if (!SplitFields(**it, Fields)) continue;
			if (!IsValidPath(Fields[0]) || !ParseLine(Fields[1], Line)) continue;

			BookmarkContainerType& Bookmarks = Files[Fields[0]];

			//One bookmark per line, the first one wins
			bool bDuplicate = false;
			for (BookmarkContainerType::const_iterator b = Bookmarks.begin(); b != Bookmarks.end() && !bDuplicate; ++b)
			{
				bDuplicate = (b->SavedLine == Line);
			}
			if (bDuplicate) continue;

			Bookmark NewBookmark;
			NewBookmark.Id = NextId++;
			NewBookmark.SavedLine = Line;
			NewBookmark.Name = Sanitize(Fields[2], MaxNameLength);
			NewBookmark.Text = Sanitize(Fields[3], MaxSnippetLength);
			NewBookmark.NextText = Sanitize(Fields[4], MaxSnippetLength);
			Bookmarks.push_back(NewBookmark);
		}
	}

	Notify(FileReset, 0, CString());
}

#pragma endregion


const LPCTSTR BookmarkStore::PreviewNamePattern = _T("TXCPreview");
const LPCTSTR BookmarkStore::PreviewStartName = _T("TXCPreviewStart");
const LPCTSTR BookmarkStore::PreviewEndName = _T("TXCPreviewEnd");

bool BookmarkStore::IsPreviewName(const CString& Name)
{
	return Name.Find(PreviewNamePattern) >= 0;
}

const CString BookmarkStore::Sanitize(const CString& Text, int MaxLength)
{
	CString Result = Text.Left(MaxLength);

	for (int i = 0; i < Result.GetLength(); ++i)
	{
		if (Result[i] < 0x20 || Result[i] == 0x7F) Result.SetAt(i, _T(' '));
	}

	return Result;
}
