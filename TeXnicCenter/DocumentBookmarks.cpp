#include "stdafx.h"
#include "DocumentBookmarks.h"

#include <algorithm>

#include "resource.h"
#include "CodeDocument.h"
#include "CodeView.h"
#include "LatexProject.h"
#include "TeXnicCenter.h"


namespace
{
	///Lines searched above and below the saved line of a bookmark.
	const int RelocationWindow = 200;

	///Minimum similarity of the bookmark's line.
	const double MinLineSimilarity = 0.5;

	///Minimum similarity of the next line, if the bookmark's line was empty.
	const double MinNextSimilarity = 0.7;

	///Names are limited to about this many characters.
	const int NameLength = 40;

	///A shortened name keeps at least this many characters.
	const int MinShortenedNameLength = 20;


	///Replaces control characters and the given blanks by spaces, collapses runs of spaces, and trims.
	const CString CollapseSpaces(const CString& Text, LPCTSTR Blanks)
	{
		CString Result;
		Result.Preallocate(Text.GetLength());

		bool bSpace = false;
		for (int i = 0; i < Text.GetLength(); ++i)
		{
			const TCHAR Ch = Text[i];

			if (Ch < 0x20 || Ch == 0x7F || Ch == _T(' ') || (Blanks && _tcschr(Blanks, Ch)))
			{
				bSpace = true;
			}
			else
			{
				//Leading spaces are dropped, trailing ones never written
				if (bSpace && !Result.IsEmpty()) Result += _T(' ');

				bSpace = false;
				Result += Ch;
			}
		}

		return Result;
	}

	typedef unsigned __int64 Trigram;

	///Returns the sorted character trigrams of the text.
	const std::vector<Trigram> GetTrigrams(const CString& Text)
	{
		std::vector<Trigram> Result;

		if (Text.GetLength() >= 3)
		{
			Result.reserve(Text.GetLength() - 2);

			for (int i = 0; i + 2 < Text.GetLength(); ++i)
			{
				Result.push_back(static_cast<Trigram>(static_cast<unsigned short>(Text[i])) << 32
								 | static_cast<Trigram>(static_cast<unsigned short>(Text[i + 1])) << 16
								 | static_cast<unsigned short>(Text[i + 2]));
			}

			std::sort(Result.begin(), Result.end());
		}

		return Result;
	}
}


DocumentBookmarks::DocumentBookmarks(CodeDocument& TheDocument)
	:Document(TheDocument)
	,pStore(NULL)
{
}

DocumentBookmarks::~DocumentBookmarks()
{
	Detach();
}

CScintillaCtrl* DocumentBookmarks::GetCtrl() const
{
	CScintillaView* pView = Document.GetView();
	return (pView && pView->GetSafeHwnd()) ? &pView->GetCtrl() : NULL;
}

const CString DocumentBookmarks::GetLineText(int Line) const
{
	return static_cast<CodeView*>(Document.GetView())->GetLineText(Line);
}

const CString DocumentBookmarks::GetSnippet(int Line) const
{
	CScintillaCtrl* pCtrl = GetCtrl();
	if (!pCtrl || Line < 0 || Line >= pCtrl->GetLineCount()) return CString();

	return NormalizeSnippet(GetLineText(Line));
}

int DocumentBookmarks::GetMarkerMask()
{
	return 1 << CodeDocument::Bookmark | 1 << CodeDocument::PreviewBookmark;
}

int DocumentBookmarks::GetMarkerType(BookmarkId Id) const
{
	const BookmarkStore::Bookmark* pBookmark = pStore ? pStore->Find(Id) : NULL;

	return (pBookmark && BookmarkStore::IsPreviewName(pBookmark->Name)) ? CodeDocument::PreviewBookmark : CodeDocument::Bookmark;
}

bool DocumentBookmarks::IsAttached() const
{
	return pStore != NULL;
}


#pragma region Attaching

const std::vector<int> DocumentBookmarks::TakePlainMarkers()
{
	std::vector<int> Lines;

	if (CScintillaCtrl* pCtrl = GetCtrl())
	{
		int Line = 0;
		while ((Line = pCtrl->MarkerNext(Line, GetMarkerMask())) >= 0)
		{
			Lines.push_back(Line++);
		}

		pCtrl->MarkerDeleteAll(CodeDocument::Bookmark);
		pCtrl->MarkerDeleteAll(CodeDocument::PreviewBookmark);
	}

	return Lines;
}

void DocumentBookmarks::Attach(const CString& Path)
{
	CLaTeXProject* pProject = theApp.GetProject();
	CScintillaCtrl* pCtrl = GetCtrl();
	if (pStore || !pProject || !pCtrl || Path.IsEmpty()) return;

	//A new project has no directory until its dialog is done. Documents opened before keep plain markers until they are saved or reopened.
	if (pProject->GetDirectory().IsEmpty()) return;

	pStore = &pProject->GetBookmarkStore();
	Key = pStore->ToKey(Path);

	const std::vector<int> PlainMarkers = TakePlainMarkers();
	const int LineCount = pCtrl->GetLineCount();
	const std::vector<BookmarkId> Ids = pStore->GetBookmarks(Key);

	//Place the markers on the lines where the text of the bookmarks is
	for (std::vector<BookmarkId>::const_iterator it = Ids.begin(); it != Ids.end(); ++it)
	{
		const BookmarkStore::Bookmark* pBookmark = pStore->Find(*it);
		const int Line = Relocate(*pBookmark, LineCount);

		Marker NewMarker;
		NewMarker.Line = Line;
		NewMarker.Handle = pCtrl->MarkerAdd(Line, GetMarkerType(*it));
		Markers[*it] = NewMarker;

		//The file has been changed elsewhere: the found line is the saved one
		if (Line != pBookmark->SavedLine) StoreSavedState(*it, Line);
	}

	pStore->Attach(Key, this);

	//Bookmarks of older versions have no name
	for (std::vector<BookmarkId>::const_iterator it = Ids.begin(); it != Ids.end(); ++it)
	{
		const BookmarkStore::Bookmark* pBookmark = pStore->Find(*it);
		if (pBookmark && pBookmark->Name.IsEmpty()) pStore->Rename(*it, SuggestName(Markers[*it].Line));
	}

	//Relocation might have moved two bookmarks onto one line
	RemoveDuplicates();

	for (std::vector<int>::const_iterator it = PlainMarkers.begin(); it != PlainMarkers.end(); ++it)
	{
		if (!pStore->FindAtLine(Key, *it)) Add(*it);
	}
}

void DocumentBookmarks::Detach()
{
	if (!pStore) return;

	KeepUnsavedPositions();

	if (CScintillaCtrl* pCtrl = GetCtrl())
	{
		for (MarkerContainerType::const_iterator it = Markers.begin(); it != Markers.end(); ++it)
		{
			pCtrl->MarkerDeleteHandle(it->second.Handle);
		}
	}

	//We are detached before the store notifies its subscribers, which ask for the lines
	BookmarkStore* pOldStore = pStore;
	const CString OldKey = Key;

	Markers.clear();
	Unsaved.clear();
	pStore = NULL;
	Key.Empty();

	pOldStore->Detach(OldKey, this);
}

void DocumentBookmarks::CheckIn(const CString& Path)
{
	if (!pStore)
	{
		//Never saved before, or saved without a project: the plain markers become bookmarks of the file.
		// The former bookmarks of the file are void, since we have overwritten it.
		if (CLaTeXProject* pProject = theApp.GetProject())
		{
			BookmarkStore& Store = pProject->GetBookmarkStore();
			Store.RemoveAll(Store.ToKey(Path));
		}

		Attach(Path);
		if (!pStore) return;
	}
	else
	{
		const CString NewKey = pStore->ToKey(Path);
		if (NewKey.CompareNoCase(Key) != 0)
		{
			//Saved under another name: the bookmarks move along.
			// We switch our key first, since Rekey() notifies the subscribers.
			const CString OldKey = Key;
			Key = NewKey;
			pStore->Rekey(OldKey, NewKey);
		}
	}

	for (MarkerContainerType::const_iterator it = Markers.begin(); it != Markers.end(); ++it)
	{
		StoreSavedState(it->first, it->second.Line);
	}

	Unsaved.clear();
}

void DocumentBookmarks::KeepUnsavedPositions()
{
	if (!pStore) return;

	for (std::set<BookmarkId>::const_iterator it = Unsaved.begin(); it != Unsaved.end(); ++it)
	{
		MarkerContainerType::const_iterator m = Markers.find(*it);
		if (m != Markers.end()) StoreSavedState(*it, m->second.Line);
	}
}

void DocumentBookmarks::StoreSavedState(BookmarkId Id, int Line)
{
	pStore->SetSavedState(Id, Line, GetSnippet(Line), GetSnippet(Line + 1));
}

#pragma endregion


#pragma region Editing

void DocumentBookmarks::OnLinesChanged()
{
	CScintillaCtrl* pCtrl = GetCtrl();
	if (!pStore || !pCtrl) return;

	std::vector<BookmarkId> Moved, Gone;

	for (MarkerContainerType::iterator it = Markers.begin(); it != Markers.end(); ++it)
	{
		const int Line = pCtrl->MarkerLineFromHandle(it->second.Handle);

		if (Line == -1)
		{
			Gone.push_back(it->first);
		}
		else if (Line != it->second.Line)
		{
			it->second.Line = Line;
			Moved.push_back(it->first);
		}
	}

	for (std::vector<BookmarkId>::const_iterator it = Gone.begin(); it != Gone.end(); ++it)
	{
		Markers.erase(*it);
		pStore->Remove(*it);
	}

	//Deleting lines moves the markers of the deleted lines onto one line
	RemoveDuplicates();

	for (std::vector<BookmarkId>::const_iterator it = Moved.begin(); it != Moved.end(); ++it)
	{
		if (Markers.find(*it) != Markers.end()) pStore->NotifyLineChanged(*it);
	}
}

void DocumentBookmarks::RemoveDuplicates()
{
	//Line -> bookmark we keep on that line
	std::map<int, BookmarkId> Keep;
	std::vector<BookmarkId> Remove;

	for (MarkerContainerType::const_iterator it = Markers.begin(); it != Markers.end(); ++it)
	{
		std::map<int, BookmarkId>::iterator k = Keep.find(it->second.Line);
		if (k == Keep.end())
		{
			Keep[it->second.Line] = it->first;
			continue;
		}

		//Identifiers grow, and we iterate in their order: the kept one is older.
		// We keep a preview bookmark, though, since the preview depends on it.
		if (GetMarkerType(it->first) == CodeDocument::PreviewBookmark
			&& GetMarkerType(k->second) != CodeDocument::PreviewBookmark)
		{
			Remove.push_back(k->second);
			k->second = it->first;
		}
		else
		{
			Remove.push_back(it->first);
		}
	}

	for (std::vector<BookmarkId>::const_iterator it = Remove.begin(); it != Remove.end(); ++it)
	{
		pStore->Remove(*it);
	}
}

void DocumentBookmarks::Toggle(int Line)
{
	if (pStore)
	{
		if (const BookmarkId Id = pStore->FindAtLine(Key, Line))
		{
			pStore->Remove(Id);
		}
		else
		{
			Add(Line);
		}
	}
	else if (CScintillaCtrl* pCtrl = GetCtrl())
	{
		//Plain markers
		if (pCtrl->MarkerGet(Line) & GetMarkerMask())
		{
			pCtrl->MarkerDelete(Line, CodeDocument::Bookmark);
			pCtrl->MarkerDelete(Line, CodeDocument::PreviewBookmark);
		}
		else
		{
			pCtrl->MarkerAdd(Line, CodeDocument::Bookmark);
		}
	}
}

void DocumentBookmarks::Add(int Line, LPCTSTR Name)
{
	if (pStore)
	{
		pStore->Add(Key, Line, Name ? CString(Name) : SuggestName(Line));
	}
	else if (CScintillaCtrl* pCtrl = GetCtrl())
	{
		//Plain markers
		pCtrl->MarkerDelete(Line, CodeDocument::Bookmark);
		pCtrl->MarkerDelete(Line, CodeDocument::PreviewBookmark);
		pCtrl->MarkerAdd(Line, (Name && BookmarkStore::IsPreviewName(Name)) ? CodeDocument::PreviewBookmark : CodeDocument::Bookmark);
	}
}

void DocumentBookmarks::RemoveAll()
{
	if (pStore)
	{
		pStore->RemoveAll(Key);
	}
	else if (CScintillaCtrl* pCtrl = GetCtrl())
	{
		pCtrl->MarkerDeleteAll(CodeDocument::Bookmark);
		pCtrl->MarkerDeleteAll(CodeDocument::PreviewBookmark);
	}
}

#pragma endregion


#pragma region IBookmarkLiveSource

int DocumentBookmarks::GetLiveLine(BookmarkId Id) const
{
	MarkerContainerType::const_iterator it = Markers.find(Id);
	return (it != Markers.end()) ? it->second.Line : -1;
}

void DocumentBookmarks::OnBookmarkAdded(BookmarkId Id, int Line)
{
	if (CScintillaCtrl* pCtrl = GetCtrl())
	{
		Marker NewMarker;
		NewMarker.Line = Line;
		NewMarker.Handle = pCtrl->MarkerAdd(Line, GetMarkerType(Id));
		Markers[Id] = NewMarker;

		Unsaved.insert(Id);
	}
}

void DocumentBookmarks::OnBookmarkRemoved(BookmarkId Id)
{
	MarkerContainerType::iterator it = Markers.find(Id);
	if (it != Markers.end())
	{
		if (CScintillaCtrl* pCtrl = GetCtrl()) pCtrl->MarkerDeleteHandle(it->second.Handle);

		Markers.erase(it);
	}

	Unsaved.erase(Id);
}

void DocumentBookmarks::OnBookmarkRenamed(BookmarkId Id)
{
	MarkerContainerType::iterator it = Markers.find(Id);
	CScintillaCtrl* pCtrl = GetCtrl();
	if (it == Markers.end() || !pCtrl) return;

	//A renamed preview bookmark might have become a regular one, or vice versa
	const int Type = GetMarkerType(Id);
	if (!(pCtrl->MarkerGet(it->second.Line) & 1 << Type))
	{
		pCtrl->MarkerDeleteHandle(it->second.Handle);
		it->second.Handle = pCtrl->MarkerAdd(it->second.Line, Type);
	}
}

void DocumentBookmarks::OnStoreDestroyed()
{
	//The markers stay as plain markers
	Markers.clear();
	Unsaved.clear();
	pStore = NULL;
	Key.Empty();
}

#pragma endregion


#pragma region Relocation

int DocumentBookmarks::Relocate(const BookmarkStore::Bookmark& TheBookmark, int LineCount) const
{
	if (LineCount <= 0) return 0;

	const int SavedLine = TheBookmark.SavedLine;
	const int ClampedLine = (std::min)((std::max)(SavedLine, 0), LineCount - 1);

	//The text did not change
	if (SavedLine < LineCount && GetSnippet(SavedLine) == TheBookmark.Text
		&& (!TheBookmark.Text.IsEmpty() || GetSnippet(SavedLine + 1) == TheBookmark.NextText))
	{
		return SavedLine;
	}

	//Nothing to look for
	if (TheBookmark.Text.IsEmpty() && TheBookmark.NextText.IsEmpty()) return ClampedLine;

	int BestLine = -1;
	double BestScore = 0;

	//We look at the nearest lines first: a later candidate has to score higher
	for (int Distance = 0; Distance <= RelocationWindow; ++Distance)
	{
		for (int Sign = -1; Sign <= 1; Sign += 2)
		{
			if (Distance == 0 && Sign == 1) continue;

			const int Line = SavedLine + Sign * Distance;
			if (Line < 0 || Line >= LineCount) continue;

			double Score;

			if (!TheBookmark.Text.IsEmpty())
			{
				const double LineSimilarity = Similarity(TheBookmark.Text, GetSnippet(Line));
				if (LineSimilarity < MinLineSimilarity) continue;

				const CString NextLineText = GetSnippet(Line + 1);
				const double NextSimilarity = (TheBookmark.NextText.IsEmpty() && NextLineText.IsEmpty()) ? 1 : Similarity(TheBookmark.NextText, NextLineText);

				Score = (2 * LineSimilarity + NextSimilarity) / 3;
			}
			else
			{
				//The bookmark was on an empty line: the next line has to match
				if (!GetSnippet(Line).IsEmpty()) continue;

				Score = Similarity(TheBookmark.NextText, GetSnippet(Line + 1));
				if (Score < MinNextSimilarity) continue;
			}

			if (Score > BestScore)
			{
				BestScore = Score;
				BestLine = Line;
			}
		}
	}

	return (BestLine != -1) ? BestLine : ClampedLine;
}

double DocumentBookmarks::Similarity(const CString& A, const CString& B)
{
	if (A == B) return 1;

	const std::vector<Trigram> TrigramsA = GetTrigrams(A);
	const std::vector<Trigram> TrigramsB = GetTrigrams(B);
	if (TrigramsA.empty() || TrigramsB.empty()) return 0;

	//Size of the intersection of the two multisets
	std::size_t Common = 0;
	std::vector<Trigram>::const_iterator a = TrigramsA.begin();
	std::vector<Trigram>::const_iterator b = TrigramsB.begin();

	while (a != TrigramsA.end() && b != TrigramsB.end())
	{
		if (*a < *b)
		{
			++a;
		}
		else if (*b < *a)
		{
			++b;
		}
		else
		{
			++Common;
			++a;
			++b;
		}
	}

	return 2.0 * Common / (TrigramsA.size() + TrigramsB.size());
}

#pragma endregion


#pragma region Names

const CString DocumentBookmarks::NormalizeSnippet(const CString& LineText)
{
	return CollapseSpaces(LineText, NULL).Left(BookmarkStore::MaxSnippetLength);
}

const CString DocumentBookmarks::MakeName(const CString& LineText)
{
	return CollapseSpaces(LineText, _T("\\/{}[]()"));
}

const CString DocumentBookmarks::ShortenName(const CString& Name)
{
	if (Name.GetLength() <= NameLength) return Name;

	//Cut at a word boundary, unless that loses too much
	CString Result = Name.Left(NameLength);
	const int Space = Result.ReverseFind(_T(' '));
	if (Space >= MinShortenedNameLength) Result.Truncate(Space);

	Result.TrimRight();
	Result += _T('\x2026'); //Horizontal ellipsis

	return Result;
}

const CString DocumentBookmarks::SuggestName(int Line) const
{
	if (CScintillaCtrl* pCtrl = GetCtrl())
	{
		const int LineCount = pCtrl->GetLineCount();

		//The nearest non-empty line, below first
		const int Offsets[] = {0, 1, -1, 2, -2};

		for (int i = 0; i < _countof(Offsets); ++i)
		{
			const int CandidateLine = Line + Offsets[i];
			if (CandidateLine < 0 || CandidateLine >= LineCount) continue;

			const CString Name = MakeName(GetLineText(CandidateLine));
			if (!Name.IsEmpty()) return ShortenName(Name);
		}
	}

	CString Result;
	Result.Format(IDS_BOOKMARK_LINE_FORMAT, Line + 1);

	return Result;
}

#pragma endregion
