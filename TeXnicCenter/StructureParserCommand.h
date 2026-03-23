#pragma once

class StructureParserCommand
{
public:
	StructureParserCommand()
		:nFlags(std::regex_constants::match_default)
		,idxMatchGroup(0)
	{}

	~StructureParserCommand()
	{}

	/** Parses the given text.
	
		@returns True, if the regular expression found a match
		and we actually have a LaTeX command here.
	*/
	bool Match(LPCTSTR lpText, LPCTSTR lpTextEnd, std::match_results<LPCTSTR>& MatchResult) const;

	///Name of this command.
	CString Name;

	///Description for this command.
	CString Description;

	///Defines how to parse LaTeX to find the command and its arguments.
	tregex RegularExpression;

	///Flags to use for matching.
	std::regex_constants::match_flag_type nFlags;

	///Which match group holds the desired content, i.e., a filename, title, caption, etc.
	int idxMatchGroup;

protected:
	/**	Checks, if there is a LaTeX-command at the specified position.

	The method simply counts the number of backslashes from the
	given position to the beginning of the string. If the number
	modular 2 is zero, then there is no command, otherwise there
	is one.

	@param lpText
	        String that contains the possible command
	        (not guaranteed to be terminated by null-character).
	@param nPos
	        Zero-based index of the first character of the possible
	        command (the backslash).

	@return
	        TRUE if there is a command at nPos, FALSE otherwise.
	 */
	bool IsCmdAt(LPCTSTR lpText, int nPos) const;
};


/** A parser command definition for input-like commands.

	This parser command is used for the internal, pre-defined input commands
	of LaTeX, which are \input{} and \include{}.
	Files captured using this command
	will appear in the list of files
	and they will be parsed using the structure parser.

	This parser command can also be established by the user
	by adding a TXCUserCommand block in a parsed tex-file like this:

	\code{.tex}
	% TXCUserCommand: InputFileTeXParse
	% Name: includetikz
	% Description: including TikZ files
	% \\includetikz\s*\{.*\}\{\s*\"?([^\}]*)\"?\s*\}
	% Filename: 1
	% Prepend: figures/
	% Append: .tikz
	\endcode

	This supports the following definition in LaTeX:

	\code{.tex}
	\newcommand{\includetikz}[2]{%
	\tikzsetnextfilename{#2}%
	\includegraphics[width=#1]{figures/#2.tikz}%
	}
	\endcode

	The user would then include TikZ files using this command
	and TeXnicCenter is able to parse those files as well:

	\code{.tex}
	\includetikz{\ltwopicwidth}{UniKDE10}
	\endcode
*/
class StructureParserCommandTeXFile : public StructureParserCommand
{
public:
	StructureParserCommandTeXFile()
		:StructureParserCommand()
	{}

	~StructureParserCommandTeXFile()
	{}

public:
	///String to add to the beginning of the captured file name. Often a directory.
	CString Prepend;
	///String to add to the end of the captured file name. Often a file extension.
	CString Append;
};


/** A parser command definition for section-like commands, i.e., headings.

	This parser command is used for the internal, pre-defined headings in LaTeX
	such as \chapter{}, \section{}, and so on.

	The user can also establish a section heading command
	by adding a TXCUserCommand block in a parsed tex-file like this:

	\code{.tex}
	% TXCUserCommand: Heading           			   												
	% Name: mysubsection
	% Description: TXC 3.0-style parsing of headers
	%\\mysubsection\s*\*?\s*([\[\{].*[\]\}])
	% Title: 1
	% Level: subsection

	\NewDocumentCommand{\mysubsection}{m}{\subsection{#1}}
	\endcode

	Supported strings for "Level" are "appendix", "part", "chapter", "section", "subsection", "subsubsection".

	The user would then write their own subsections using this command
	and TeXnicCenter is able to detect them as well:

	\code{.tex}
	\mysubsection{A visible subsection}
	\endcode
*/
class StructureParserCommandHeading : public StructureParserCommand
{
public:
	StructureParserCommandHeading()
		:StructureParserCommand()
	{}

	~StructureParserCommandHeading()
	{}

public:
	///Depth of the heading
	int Depth;

public:
	static const std::map<const CString, const int> HeadingTypeToDepth;
};


/** An array of user-defined parser commands of a given type.
* 
*	Call Match() to get the index of the first matching command in the array.
*/
template <typename T>
class StructureParserCommandList : public std::vector<T>
{
public:
	StructureParserCommandList()
	{}

	virtual ~StructureParserCommandList()
	{}

	///Parses all commands, stops at the first match.
	///Returns -1, if no command matches, otherwise the index of the matching command.
	int Match(LPCTSTR lpText, LPCTSTR lpTextEnd, std::match_results<LPCTSTR>& MatchResult) const
	{
		for (int i(0);i<size();i++)
		{
			if ((*this)[i].Match(lpText, lpTextEnd, MatchResult)) return i;
		}

		return -1;
	}

};
