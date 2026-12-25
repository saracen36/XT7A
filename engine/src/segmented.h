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

// [[ XT7A ]] A segmented control is a container classic control: a single
// rounded rectangle divided into square-edged segments (MCSegmentCtl children).
// It subclasses MCGroup to inherit child storage, chunk/container resolution
// and child serialization. The control owns the chrome: outer rounded frame,
// divider lines and the selection background of each segment.

#ifndef	SEGMENTED_H
#define	SEGMENTED_H

#include "group.h"

class MCSegmentCtl;

class MCSegmented : public MCGroup
{
	static MCPropertyInfo kProperties[];
	static MCObjectPropertyTable kPropertyTable;

public:
	MCSegmented();
	MCSegmented(const MCSegmented &gref);
	virtual ~MCSegmented();

	// virtual functions from MCObject
	virtual Chunk_term gettype() const;
	virtual const char *gettypestring();
	virtual const MCObjectPropertyTable *getpropertytable(void) const { return &kPropertyTable; }

	virtual void setrect(const MCRectangle &nrect);
	virtual void recompute();
	virtual bool computeminrect(Boolean scrolling);
	virtual MCControl *clone(Boolean attach, Object_pos p, bool invisible);
	virtual void draw(MCDC *dc, const MCRectangle &dirty, bool p_isolated, bool p_sprite);
	virtual Boolean mfocus(int2 x, int2 y);
	virtual MCControl *findnum(Chunk_term type, uint2 &num);
	virtual MCControl *findname(Chunk_term type, MCNameRef p_name);
	virtual MCControl *findid(Chunk_term type, uint4 inid, Boolean alt);
	virtual Boolean count(Chunk_term otype, MCObject *stop, uint2 &num);

	virtual IO_stat extendedsave(MCObjectOutputStream& p_stream, uint4 p_part);
	virtual IO_stat extendedload(MCObjectInputStream& p_stream, uint32_t version, uint4 p_length);

	// Lays the segment children out as equal-width cells covering rect.
	void layoutsegments();

	// Finds a segment child by name, or by 1-based index if the string is
	// an integer. Returns nil if there is no match.
	MCSegmentCtl *findsegment(MCStringRef p_value);

	// Clears the hilited state of every segment except p_except.
	void unhilitesiblings(MCSegmentCtl *p_except);

	// Returns the number of segment children.
	uint2 segmentcount() const;

	// The corner radius used for the outer rounded ends.
	uint2 getradius() const;

	// Property accessors.
	void GetSegmentNames(MCExecContext &ctxt, MCStringRef &r_names);
	void SetSegmentNames(MCExecContext &ctxt, MCStringRef p_names);
	void GetSelectedSegment(MCExecContext &ctxt, MCStringRef &r_name);
	void SetSelectedSegment(MCExecContext &ctxt, MCStringRef p_name);
	void GetRoundRadius(MCExecContext &ctxt, integer_t &r_radius);
	void SetRoundRadius(MCExecContext &ctxt, integer_t p_radius);

	// [[ XT7A ]] Explicit corner radius for the outer rounded ends; 0 means
	// automatic (computed from the control height).
	uint2 roundradius;
};
#endif
