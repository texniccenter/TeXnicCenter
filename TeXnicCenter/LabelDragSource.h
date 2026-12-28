#pragma once

#include <map>
#include <functional>

#include "DragSourceBase.h"
#include "StructureItem.h"

class LabelDragSource :
	public DragSourceBase
{
public:
	///Creates the text to be dropped from the dragged items.
	typedef std::function<const CString (const StructureItemContainer&)> FormatFunctionType;

private:
	// Maps a key combination such as 0, MK_SHIFT, MK_SHIFT|MK_CONTROL
	// to a label formatting function
	typedef std::map<UINT,FormatFunctionType> KeyStateFormatLabelContainerType;
	KeyStateFormatLabelContainerType key_to_format_;

	typedef std::map<UINT,UINT> KeyStateMessageContainerType;
	KeyStateMessageContainerType key_to_message_;

public:
	LabelDragSource();
	~LabelDragSource();

	/** Sets the items to be dragged. Call this before DoDragDrop().

		@param Items The items in the order in which they shall appear in the text. Can be empty.
	*/
	void SetDraggedItems(const StructureItemContainer& Items);

	void MapKeyStateToFormat(UINT key, const FormatFunctionType& func);
	void RemoveKeyStateToFormat(UINT key);
	void ClearKeyStateToFormat();
	void MapKeyStateToMessage(UINT key, UINT id);
	void RemoveKeyStateToMessage(UINT key);
	void ClearKeyStateToMessage();
	HRESULT DoDragDrop(DWORD effects, LPDWORD result);

protected:
	const CString GetRef( UINT keystate, const StructureItemContainer &items ) const;

	void OnDragKeyStateChanged(UINT keystate);
	void OnEndDragDrop();
	void OnDragGetData(SimpleDataObject* o);

	void UpdateMessageText( UINT keystate, CString& text, const StructureItemContainer &items );

private:
	///Copies of the items that are being dragged.
	StructureItemContainer DraggedItems;
};
