#include "stdafx.h"
#include "Speller.h"

#include <fstream>
#include <sstream>
#include <algorithm>
#include <functional>
#include <iterator>
#include <memory>

#include "EncodingConverter.h"


Speller::Speller( LPCTSTR affpath, LPCTSTR dpath, LPCTSTR key /*= 0*/ ) 
: added_modified_(false)
, ignored_modified_(false)
, LoadedAffPath(affpath)
, LoadedDictPath(dpath)
{
	std::ifstream in(affpath);
	std::string line;

	bool stop = false;

	// Search for SET <encoding>
	while (!stop) {
		if (getline(in,line)) {
			if (!line.empty() && line[0] != '#' && line.size() > 5) {
				const std::string head("SET");
				std::string::size_type pos1 = line.find(head);

				if (pos1 != std::string::npos) {
					pos1 += head.size();

					std::string::size_type pos2 = line.find_first_not_of(" \t",pos1);

					if (pos2 == std::string::npos)
						pos2 = pos1; // Something like SETUTF-8 occurred, without a space in between

					std::string::size_type pos3 = line.find_first_of(" \t",pos2);

					to_code_.assign(line,pos2,pos3 - pos2);
					stop = true;
				}
			}
		}
		else
			stop = true;
	}

	in.close();

	if (!to_code_.empty()) {
		// Make sure the encoding can be used with iconv
		if (!IsEncodingAvailable(to_code_.c_str())) {
#ifdef _DEBUG
			const std::string old_to_code = to_code_;
#endif
			// Fall back to user's ANSI code page
			std::ostringstream oss;
			oss << "CP" << ::GetACP();
			to_code_ = oss.str();

#ifdef _DEBUG
			USES_CONVERSION;
#endif
			TRACE2("Encoding scheme %s not found, falling back to %s",A2CT(old_to_code.c_str()),
				A2CT(to_code_.c_str()));
		}
	}
	
	utf8_ = to_code_ == "UTF-8";

	USES_CONVERSION;
	spell_.reset(new Hunspell(T2CA(affpath),T2CA(dpath),T2CA(key)));
}

bool Speller::SameLanguage(const CString& affpath, const CString& dpath) const
{
	return (affpath == LoadedAffPath && dpath == LoadedDictPath);
}

bool Speller::IsAddedModified() const
{
	return added_modified_;
}

bool Speller::IsIgnoredModified() const
{
	return ignored_modified_;
}

int Speller::Add( LPCTSTR w )
{
	if (added_words_.insert(w).second)
		added_modified_ = true;

	return DoAdd(w);
}

void Speller::AddDictionary( LPCTSTR dpath, LPCTSTR key /*= 0*/ )
{
	USES_CONVERSION;
	spell_->add_dic(T2CA(dpath),T2CA(key));
}

int Speller::Remove( LPCTSTR word )
{
	std::vector<char> buffer;

#ifdef UNICODE
	UTF16toUTF8(word,std::wcslen(word),buffer);
#else
	ANSItoUTF8(word,std::strlen(word),buffer);
#endif

	buffer.push_back(0);

	return RemoveUTF8(&buffer[0]);
}

void Speller::Ignore( LPCTSTR word )
{
	if (ignored_words_.insert(word).second)
		ignored_modified_ = true;
}

bool Speller::Spell( LPCTSTR word )
{
	std::vector<char> buffer;

#ifdef UNICODE
	UTF16toUTF8(word,std::wcslen(word),buffer);
#else
	ANSItoUTF8(word,std::strlen(word),buffer);
#endif

	buffer.push_back(0);

	bool result = SpellUTF8(&buffer[0]) != 0;

	if (!result)
		result = added_words_.find(word) != added_words_.end() ||
		ignored_words_.find(word) != ignored_words_.end();

	return result;
}

int Speller::Suggest( LPCTSTR word, CStringArray& a )
{
	std::vector<char> buffer;

#ifdef UNICODE
	UTF16toUTF8(word,std::wcslen(word),buffer);
#else
	ANSItoUTF8(word,std::strlen(word),buffer);
#endif

	buffer.push_back(0);

	return SuggestUTF8(&buffer[0],a);
}

void Speller::DoConvertFromUTF8(const char* word, std::vector<char>& buffer)
{
	FromUTF8(to_code_.c_str(),word,std::strlen(word),buffer);
	buffer.push_back(0); // Terminating null
}

int Speller::SuggestUTF8( const char* word, CStringArray& a )
{
	a.RemoveAll();

	std::vector<std::string> suggestions;

	if (!utf8_) {
		std::vector<char> buffer;
		DoConvertFromUTF8(word,buffer);
		
		suggestions = spell_->suggest(std::string(&buffer[0]));
	}
	else
		suggestions = spell_->suggest(std::string(word));

	std::vector<wchar_t> buffer;

	for (std::size_t i = 0; i < suggestions.size(); ++i)
	{
		const std::string& s = suggestions[i];

		if (utf8_)
			UTF8toUTF16(s.c_str(),s.size(),buffer);
		else
			ToUTF16(to_code_.c_str(),s.c_str(),s.size(),buffer);

		if (!buffer.empty())
			a.Add(CStringW(&buffer[0],static_cast<int>(buffer.size())));

		buffer.clear();
	}

	return a.GetSize();
}

void Speller::LoadIgnoredWords( LPCTSTR path )
{
	LoadWords(path, ignored_words_);
}

void Speller::SaveIgnoredWords( LPCTSTR path )
{
	if (SaveWords(path, ignored_words_))
		ignored_modified_ = false;
}

void Speller::LoadPersonalDictionary( LPCTSTR path )
{
	if (LoadWords(path, added_words_)) {
		using std::bind;
		using namespace std::placeholders;

		std::for_each(added_words_.begin(),added_words_.end(),
			bind(&Speller::DoLoadAdd,this,_1));
	}
}

void Speller::SavePersonalDictionary( LPCTSTR path )
{
	if (SaveWords(path, added_words_))
		added_modified_ = false;
}

void Speller::DoLoadAdd( const StringType& s )
{
	DoAdd(s.c_str());
}

bool Speller::SpellUTF8( const char* word )
{
	bool result;

	if (!utf8_) {
		std::vector<char> buffer;
		FromUTF8(to_code_.c_str(),word,std::strlen(word),buffer);

		buffer.push_back(0); // Terminating null

		result = spell_->spell(std::string(&buffer[0]));
	}
	else
		result = spell_->spell(std::string(word));

	if (!result) {
#ifdef UNICODE
		std::vector<wchar_t> buffer;
		UTF8toUTF16(word,std::strlen(word),buffer);
#else
		std::vector<char> buffer;
		UTF8toANSI(word,std::strlen(word),buffer);
#endif

		if (!buffer.empty()) {
			StringType w(&buffer[0],buffer.size());
			
			result = added_words_.find(w) != added_words_.end() ||
				ignored_words_.find(w) != ignored_words_.end();
		}
	}

	return result;
}

void Speller::IgnoreUTF8( const char* word )
{
#ifdef UNICODE
	std::vector<wchar_t> buffer;
	UTF8toUTF16(word,std::strlen(word),buffer);
#else
	std::vector<char> buffer;
	UTF8toANSI(word,std::strlen(word),buffer);
#endif

	buffer.push_back(0);

	if (ignored_words_.insert(&buffer[0]).second)
		ignored_modified_ = true;
}

int Speller::RemoveUTF8( const char* word )
{
	int result;

	if (!utf8_) {
		std::vector<char> buffer;
		DoConvertFromUTF8(word,buffer);
		
		result = spell_->remove(&buffer[0]);
	}
	else
		result = spell_->remove(word);

	return result;
}

int Speller::AddUTF8( const char* word )
{
	int result;

	if (!utf8_) {
		std::vector<char> buffer;
		DoConvertFromUTF8(word,buffer);

		result = spell_->add(&buffer[0]);
	}
	else
		result = spell_->add(word);

#ifdef UNICODE
	std::vector<wchar_t> buffer;
	UTF8toUTF16(word,std::strlen(word),buffer);
#else
	std::vector<wchar_t> buffer;
	UTF8toANSI(word,std::strlen(word),buffer);
#endif

	buffer.push_back(0);

	if (added_words_.insert(&buffer[0]).second)
		added_modified_ = true;

	return result;
}

int Speller::DoAdd( LPCTSTR w )
{
	std::vector<char> buffer;

	if (utf8_) {
#ifdef UNICODE
		UTF16toUTF8(w,std::wcslen(w),buffer);
#else
		ANSItoUTF8(w,std::strlen(w),buffer);
#endif
	}
	else {
#ifdef UNICODE
		FromUTF16(to_code_.c_str(),w,std::wcslen(w),buffer);
#else
		FromANSI(to_code_.c_str(),w,std::strlen(w),buffer);
#endif
	}

	buffer.push_back(0);

	return spell_->add(&buffer[0]);
}

bool Speller::SaveWords( LPCTSTR path, const WordContainer& words )
{
	CAtlFile file;
	bool result = false;

	if (SUCCEEDED(file.Create(path, GENERIC_WRITE, FILE_SHARE_READ, OPEN_ALWAYS)))
	{
		WordContainer::const_iterator it = words.begin();
		std::vector<char> data;

		for (; it != words.end(); ++it) 
		{
			data.clear();
			const StringType text = *it + _T("\n");

			UTF16toUTF8(text.c_str(), text.size(), data);

			if (!data.empty())
				file.Write(&data[0], static_cast<DWORD>(data.size()));
		}

		result = true;
	}

	return result;
}

bool Speller::LoadWords( LPCTSTR path, WordContainer& words )
{
	CAtlFile file;
	bool result = false;

	if (SUCCEEDED(file.Create(path, GENERIC_READ, FILE_SHARE_READ, OPEN_EXISTING))) {
		ULONGLONG size = 0;
		file.GetSize(size);

		if (size > 0) {
			std::vector<char> data(static_cast<unsigned>(size));

			if (SUCCEEDED(file.Read(&data[0], static_cast<DWORD>(data.size())))) {
				std::vector<wchar_t> unicode;
				UTF8toUTF16(&data[0], data.size(), unicode);

				std::wistringstream in(std::wstring(&unicode[0], unicode.size()));
				typedef std::istream_iterator<StringType,StringType::value_type,
					StringType::traits_type> iterator;

				std::copy(iterator(in),iterator(),std::inserter(words,words.end()));
				result = true;
			}
		}
	}

	return result;
}
