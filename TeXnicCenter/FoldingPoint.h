#pragma once

#include <iostream>
#include <vector>


///A folding point in a CodeDocument, i.e., a line where the text can be folded.
class FoldingPoint
{
//Construction / Deconstruction
public:
	explicit FoldingPoint(int NewLine = -1, bool bNewContracted = false);

//Methods
public:
	int GetLine() const;
	void SetLine(int NewLine);

	bool IsContracted() const;
	void SetContracted(bool bNewContracted);

	bool operator==(const FoldingPoint& Other) const;
	bool operator!=(const FoldingPoint& Other) const;

//Attributes
private:
	///The line of the folding point.
	int Line;

	///Whether the text below the folding point is folded.
	bool bContracted;
};


typedef std::vector<FoldingPoint> FoldingPointContainerType;


///Writes the line of the folding point.
///We do not write the contracted state, since we store only contracted folding points.
template <class Ch, class Tr>
inline std::basic_ostream<Ch, Tr>& operator<<(std::basic_ostream<Ch, Tr>& Out, const FoldingPoint& Point)
{
	ASSERT(Point.GetLine() != -1);
	return Out << Point.GetLine();
}

///Reads the line of the folding point.
template <class Ch, class Tr>
inline std::basic_istream<Ch, Tr>& operator>>(std::basic_istream<Ch, Tr>& In, FoldingPoint& Point)
{
	int Line;
	if (In >> Line) Point.SetLine(Line);

	return In;
}
