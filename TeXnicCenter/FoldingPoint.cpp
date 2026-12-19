#include "stdafx.h"
#include "FoldingPoint.h"


FoldingPoint::FoldingPoint(int NewLine /*= -1*/, bool bNewContracted /*= false*/)
	:Line(NewLine)
	,bContracted(bNewContracted)
{
}

int FoldingPoint::GetLine() const
{
	return Line;
}

void FoldingPoint::SetLine(int NewLine)
{
	ASSERT(NewLine >= -1);
	Line = NewLine;
}

bool FoldingPoint::IsContracted() const
{
	return bContracted;
}

void FoldingPoint::SetContracted(bool bNewContracted)
{
	bContracted = bNewContracted;
}

bool FoldingPoint::operator==(const FoldingPoint& Other) const
{
	return Line == Other.Line;
}

bool FoldingPoint::operator!=(const FoldingPoint& Other) const
{
	return !(*this == Other);
}
