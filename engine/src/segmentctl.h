/* Copyright (C) 2003-2015 LiveCode Ltd.

This file is part of LiveCode.

LiveCode is free software; you can redistribute it and/or modify it under
the terms of the GNU General Public License v3 as published by the Free
Software Foundation.

LiveCode is distributed in the hope that it will be useful, but WITHOUT ANY
WARRANTY; without even the implied warranty of MERCHANTABILITY or
FITNESS FOR A PARTICULAR PURPOSE.  See the GNU General Public License
for more details.

You should have received a copy of the GNU General Public License
along with LiveCode.  If not see <http://www.gnu.org/licenses/>.  */

// [[ XT7A ]] A segment is a child control of an MCSegmented (segmented
// control). It subclasses MCButton to inherit name/label/hilite/script
// machinery, but draws only its label - the parent supplies the chrome
// (outer rounded rect, dividers, selection fill). The class is named
// MCSegmentCtl because MCSegment is the field text-layout segment class.

#ifndef	SEGMENTCTL_H
#define	SEGMENTCTL_H

#include "button.h"

class MCSegmentCtl : public MCButton
{
	static MCPropertyInfo kProperties[];
	static MCObjectPropertyTable kPropertyTable;

public:
	MCSegmentCtl();
	MCSegmentCtl(const MCSegmentCtl &sref);
	virtual ~MCSegmentCtl();

	// virtual functions from MCObject
	virtual Chunk_term gettype() const;
	virtual const char *gettypestring();
	virtual const MCObjectPropertyTable *getpropertytable(void) const { return &kPropertyTable; }

	// virtual functions from MCControl
	virtual Boolean mdown(uint2 which);
	virtual Boolean mup(uint2 which, bool p_release);
	virtual Boolean mfocus(int2 x, int2 y);
	virtual void munfocus();
	virtual Boolean doubledown(uint2 which);
	virtual Boolean doubleup(uint2 which);
	virtual void draw(MCDC *dc, const MCRectangle &dirty, bool p_isolated, bool p_sprite);
	virtual MCControl *clone(Boolean attach, Object_pos p, bool invisible);
	virtual MCControl *findnum(Chunk_term type, uint2 &num);
	virtual MCControl *findname(Chunk_term type, MCNameRef p_name);
	virtual Boolean count(Chunk_term otype, MCObject *stop, uint2 &num);
	virtual IO_stat load(IO_handle stream, uint32_t version);

	// Segment-specific state helpers (the parent MCSegmented manages
	// exclusive selection itself rather than using MCButton's family radio).
	void setselected(bool p_selected);
	bool getselected() const { return (state & CS_HILITED) != 0; }

	// The segment's text property resolves to its label (or name).
	void GetText(MCExecContext &ctxt, MCStringRef &r_text);
	void SetText(MCExecContext &ctxt, MCStringRef p_text);
};
#endif
