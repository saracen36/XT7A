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

// [[ XT7A ]] Segmented control: a single rounded rectangle divided into
// square-edged segments (MCSegmentCtl children).

#include "prefix.h"

#include "globdefs.h"
#include "filedefs.h"
#include "objdefs.h"
#include "parsedef.h"
#include "mcio.h"

#include "handler.h"
#include "hndlrlst.h"
#include "sellst.h"
#include "stack.h"
#include "tooltip.h"
#include "group.h"
#include "card.h"
#include "cdata.h"
#include "button.h"
#include "segmented.h"
#include "segmentctl.h"
#include "mcerror.h"
#include "util.h"
#include "font.h"
#include "redraw.h"
#include "context.h"
#include "objectstream.h"

#include "globals.h"
#include "exec.h"

////////////////////////////////////////////////////////////////////////////////

MCPropertyInfo MCSegmented::kProperties[] =
{
	// [[ XT7A ]] The return-delimited list of segment names (read/write -
	// setting it rebuilds the segment children) and the name of the
	// currently hilited segment.
	DEFINE_RW_OBJ_PROPERTY(P_SEGMENT_NAMES, String, MCSegmented, SegmentNames)
	DEFINE_RW_OBJ_PROPERTY(P_SELECTED_SEGMENT, String, MCSegmented, SelectedSegment)
	DEFINE_RW_OBJ_PROPERTY(P_ROUND_RADIUS, Int16, MCSegmented, RoundRadius)
};

MCObjectPropertyTable MCSegmented::kPropertyTable =
{
	&MCGroup::kPropertyTable,
	sizeof(kProperties) / sizeof(kProperties[0]),
	&kProperties[0],
};

////////////////////////////////////////////////////////////////////////////////

MCSegmented::MCSegmented()
{
	// A segmented control is opaque with a visible frame - the chrome is
	// drawn by the control itself rather than by a theme.
	flags |= F_OPAQUE;
	roundradius = 0;
}

// [[ XT7A ]] MCGroup's one-argument copy constructor leaves the group
// members uninitialised (its body builds a discarded temporary), so the
// two-argument form is used to get a properly initialised clone.
MCSegmented::MCSegmented(const MCSegmented &gref) : MCGroup(gref, false)
{
	roundradius = gref.roundradius;
}

MCSegmented::~MCSegmented()
{
}

Chunk_term MCSegmented::gettype() const
{
	return CT_SEGMENTED;
}

const char *MCSegmented::gettypestring()
{
	return MCsegmentedstring;
}

////////////////////////////////////////////////////////////////////////////////

uint2 MCSegmented::segmentcount() const
{
	uint2 t_count;
	t_count = 0;
	if (controls != NULL)
	{
		MCControl *cptr = controls;
		do
		{
			if (cptr->gettype() == CT_SEGMENT)
				t_count++;
			cptr = cptr->next();
		}
		while (cptr != controls);
	}
	return t_count;
}

uint2 MCSegmented::getradius() const
{
	uint2 t_radius;
	if (roundradius != 0)
		t_radius = roundradius;
	else
	{
		t_radius = rect.height / 3;
		if (t_radius > 10)
			t_radius = 10;
	}
	uint2 t_max;
	t_max = MCU_min(rect.width, rect.height) >> 1;
	if (t_radius > t_max)
		t_radius = t_max;
	return t_radius;
}

void MCSegmented::layoutsegments()
{
	uint2 t_count;
	t_count = segmentcount();
	if (t_count == 0 || controls == NULL)
		return;

	// Distribute the width as evenly as possible: the first (width % count)
	// segments get one extra pixel.
	uint2 t_index, t_extra;
	int2 t_x;
	t_index = 0;
	t_extra = rect.width % t_count;
	t_x = rect.x;

	MCControl *cptr = controls;
	do
	{
		if (cptr->gettype() == CT_SEGMENT)
		{
			MCRectangle t_segrect;
			t_segrect.x = t_x;
			t_segrect.y = rect.y;
			t_segrect.width = rect.width / t_count + (t_index < t_extra ? 1 : 0);
			t_segrect.height = rect.height;
			t_x += t_segrect.width;
			if (t_index == t_count - 1)
				t_segrect.width = rect.x + rect.width - t_segrect.x;
			cptr->setrect(t_segrect);
			t_index++;
		}
		cptr = cptr->next();
	}
	while (cptr != controls);
}

void MCSegmented::unhilitesiblings(MCSegmentCtl *p_except)
{
	if (controls == NULL)
		return;
	MCControl *cptr = controls;
	do
	{
		if (cptr != p_except && cptr->gettype() == CT_SEGMENT)
			static_cast<MCSegmentCtl *>(cptr)->setselected(false);
		cptr = cptr->next();
	}
	while (cptr != controls);
}

MCSegmentCtl *MCSegmented::findsegment(MCStringRef p_value)
{
	if (controls == NULL || p_value == nil)
		return nil;

	// Numeric values select by 1-based index; otherwise match by name.
	int4 t_index;
	if (MCU_stoi4(p_value, t_index))
	{
		if (t_index < 1)
			return nil;
		MCControl *cptr = controls;
		uint2 t_count = 0;
		do
		{
			if (cptr->gettype() == CT_SEGMENT && ++t_count == (uint2)t_index)
				return static_cast<MCSegmentCtl *>(cptr);
			cptr = cptr->next();
		}
		while (cptr != controls);
		return nil;
	}

	MCControl *cptr = controls;
	do
	{
		if (cptr->gettype() == CT_SEGMENT &&
		    MCStringIsEqualTo(p_value, MCNameGetString(cptr->getname()),
		                      kMCCompareCaseless))
			return static_cast<MCSegmentCtl *>(cptr);
		cptr = cptr->next();
	}
	while (cptr != controls);
	return nil;
}

////////////////////////////////////////////////////////////////////////////////

void MCSegmented::setrect(const MCRectangle &nrect)
{
	rect = nrect;
	layoutsegments();
}

// [[ XT7A ]] The segments are presentation children, not editable controls:
// they must never receive mouse focus in editing tools, otherwise the
// container can neither be selected nor moved.
Boolean MCSegmented::mfocus(int2 x, int2 y)
{
	Tool t_tool;
	t_tool = getstack()->gettool(this);
	if (t_tool == T_BROWSE || t_tool == T_HELP)
		return MCGroup::mfocus(x, y);
	return MCControl::mfocus(x, y);
}

void MCSegmented::recompute()
{
	layoutsegments();
}

// [[ XT7A ]] The rect of a segmented control is authoritative: the segment
// children are laid out to fill it (layoutsegments), so membership changes
// must never resize the control to the union of the children the way an
// ordinary unlocked group does. New segments are created with the template's
// rect before layoutsegments runs, so without this append/remove would
// collapse the control's rect towards the template's (i.e. the origin).
bool MCSegmented::computeminrect(Boolean scrolling)
{
	computecrect();
	minrect.x -= leftmargin;
	minrect.y -= topmargin;
	minrect.width += leftmargin + rightmargin;
	minrect.height += topmargin + bottommargin;
	if (flags & F_SHOW_BORDER)
		minrect = MCU_reduce_rect(minrect, -borderwidth);
	return false;
}

MCControl *MCSegmented::clone(Boolean attach, Object_pos p, bool invisible)
{
	MCSegmented *newcontrol;
	newcontrol = new MCSegmented(*this);
	if (attach)
		newcontrol->attach(p, invisible);
	return newcontrol;
}

////////////////////////////////////////////////////////////////////////////////

MCControl *MCSegmented::findnum(Chunk_term type, uint2 &num)
{
	if (type == CT_SEGMENTED && num-- == 0)
		return this;
	return MCGroup::findnum(type, num);
}

MCControl *MCSegmented::findname(Chunk_term type, MCNameRef p_name)
{
	if (type == CT_SEGMENTED &&
	        MCU_matchname(p_name, gettype(), getname()))
		return this;
	return MCGroup::findname(type, p_name);
}

MCControl *MCSegmented::findid(Chunk_term type, uint4 inid, Boolean alt)
{
	if (type == CT_SEGMENTED && (inid == obj_id || (alt && inid == altid)))
		return this;
	return MCGroup::findid(type, inid, alt);
}

Boolean MCSegmented::count(Chunk_term type, MCObject *stop, uint2 &num)
{
	if (type == CT_SEGMENTED)
		num++;
	return MCGroup::count(type, stop, num);
}

////////////////////////////////////////////////////////////////////////////////

void MCSegmented::draw(MCDC *dc, const MCRectangle &p_dirty, bool p_isolated, bool p_sprite)
{
	// Segments are kept laid out lazily so that membership changes made
	// outside setrect (create/delete/inspector) are reflected here.
	layoutsegments();

	MCRectangle dirty;
	dirty = p_dirty;

	if (!p_isolated)
	{
		if (!p_sprite)
		{
			dc->setopacity(blendlevel * 255 / 100);
			dc->setfunction(ink);
		}

		if (m_bitmap_effects == NULL)
			dc->begin(p_sprite || ink == GXcopy ? false : true);
		else
		{
			if (!dc->begin_with_effects(m_bitmap_effects, rect))
				return;
			dirty = dc->getclip();
		}
	}

	uint2 t_radius;
	t_radius = getradius();

	// Fill the background: a rounded rect covering the whole control. The
	// segments clip their own fills to their cell rects, so the rounded
	// outer ends come from this background fill showing through.
	if (flags & F_OPAQUE)
	{
		setforeground(dc, DI_BACK, False);
		dc->fillroundrect(rect, t_radius);
	}

	// Draw the segment children: each draws its own hilite fill and label.
	MCRectangle drect;
	drect = MCU_intersect_rect(dirty, rect);
	if (drect.width != 0 && drect.height != 0 && controls != NULL)
	{
		MCControl *cptr = controls;
		do
		{
			cptr->redraw(dc, drect);
			cptr = cptr->next();
		}
		while (cptr != controls);
	}

	// Divider lines between the segments.
	uint2 t_count;
	t_count = segmentcount();
	if (t_count > 1 && controls != NULL)
	{
		setforeground(dc, DI_BORDER, False);
		MCControl *cptr = controls;
		uint2 t_index = 0;
		do
		{
			if (cptr->gettype() == CT_SEGMENT && ++t_index < t_count)
			{
				const MCRectangle &t_segrect = cptr->getrect();
				dc->drawline(t_segrect.x + t_segrect.width, rect.y,
				             t_segrect.x + t_segrect.width, rect.y + rect.height);
			}
			cptr = cptr->next();
		}
		while (cptr != controls);
	}

	// The outer rounded frame.
	if (flags & F_SHOW_BORDER || borderwidth > 0)
	{
		setforeground(dc, DI_BORDER, False);
		dc->drawroundrect(rect, t_radius);
	}

	if (!p_isolated)
	{
		dc->end();

		if (getstate(CS_SELECTED))
			drawselected(dc);
	}
}

////////////////////////////////////////////////////////////////////////////////

void MCSegmented::GetSegmentNames(MCExecContext &ctxt, MCStringRef &r_names)
{
	MCAutoListRef t_list;
	if (!MCListCreateMutable('\n', &t_list))
	{
		ctxt . Throw();
		return;
	}

	if (controls != NULL)
	{
		MCControl *cptr = controls;
		bool t_first = true;
		do
		{
			if (cptr->gettype() == CT_SEGMENT)
			{
				MCAutoStringRef t_name;
				if (!MCStringCopy(MCNameGetString(cptr->getname()), &t_name) ||
				    !MCListAppend(*t_list, *t_name))
				{
					ctxt . Throw();
					return;
				}
			}
			cptr = cptr->next();
		}
		while (cptr != controls);
	}

	if (MCListCopyAsString(*t_list, r_names))
		return;

	ctxt . Throw();
}

void MCSegmented::SetSegmentNames(MCExecContext &ctxt, MCStringRef p_names)
{
	uindex_t t_count = MCStringCountChar(p_names, MCRangeMake(0, MCStringGetLength(p_names)), '\n', kMCStringOptionCompareExact) + 1;

	// Build the new segment list first so a failed creation can't leave a
	// half-updated control.
	MCAutoArray<MCSegmentCtl *> t_new_segments;
	if (!t_new_segments . New(t_count))
	{
		ctxt . Throw();
		return;
	}

	MCRange t_range;
	t_range . offset = 0;
	uindex_t t_created = 0;
	bool t_ok = true;
	for (uindex_t i = 0; t_ok && i < t_count; i++)
	{
		uindex_t t_delimiter;
		if (MCStringFirstIndexOfChar(p_names, '\n', t_range . offset, kMCStringOptionCompareExact, t_delimiter))
			t_range . length = t_delimiter - t_range . offset;
		else
			t_range . length = MCStringGetLength(p_names) - t_range . offset;

		MCAutoStringRef t_name;
		MCNewAutoNameRef t_nameref;
		t_ok = MCStringCopySubstring(p_names, t_range, &t_name) &&
		       MCNameCreate(*t_name, &t_nameref);
		if (t_ok)
		{
			t_new_segments[i] = new MCSegmentCtl(*MCtemplatesegment);
			t_new_segments[i]->setparent(this);
			t_new_segments[i]->setname(*t_nameref);
			t_created++;
		}
		t_range . offset += t_range . length + 1;
	}

	if (!t_ok)
	{
		for (uindex_t i = 0; i < t_created; i++)
			delete t_new_segments[i];
		ctxt . Throw();
		return;
	}

	// Remove the existing segments one at a time.
	while (true)
	{
		MCSegmentCtl *t_old = nil;
		if (controls != NULL)
		{
			MCControl *cptr = controls;
			do
			{
				if (cptr->gettype() == CT_SEGMENT)
				{
					t_old = static_cast<MCSegmentCtl *>(cptr);
					break;
				}
				cptr = cptr->next();
			}
			while (cptr != controls);
		}
		if (t_old == nil)
			break;
		removecontrol(t_old, False);
		delete t_old;
	}

	for (uindex_t i = 0; i < t_count; i++)
		appendcontrol(t_new_segments[i]);

	layoutsegments();
	layer_redrawall();
}

void MCSegmented::GetSelectedSegment(MCExecContext &ctxt, MCStringRef &r_name)
{
	if (controls != NULL)
	{
		MCControl *cptr = controls;
		do
		{
			if (cptr->gettype() == CT_SEGMENT &&
			    static_cast<MCSegmentCtl *>(cptr)->getselected())
			{
				if (MCStringCopy(MCNameGetString(cptr->getname()), r_name))
					return;
				ctxt . Throw();
				return;
			}
			cptr = cptr->next();
		}
		while (cptr != controls);
	}
	r_name = MCValueRetain(kMCEmptyString);
}

void MCSegmented::SetSelectedSegment(MCExecContext &ctxt, MCStringRef p_name)
{
	if (MCStringIsEmpty(p_name))
	{
		unhilitesiblings(nil);
		return;
	}

	MCSegmentCtl *t_segment;
	t_segment = findsegment(p_name);
	if (t_segment == nil)
	{
		ctxt . LegacyThrow(EE_CHUNK_CANTFINDOBJECT, p_name);
		return;
	}

	t_segment->setselected(true);
	unhilitesiblings(t_segment);
}

void MCSegmented::GetRoundRadius(MCExecContext &ctxt, integer_t &r_radius)
{
	r_radius = roundradius;
}

void MCSegmented::SetRoundRadius(MCExecContext &ctxt, integer_t p_radius)
{
	integer_t t_radius;
	t_radius = p_radius;
	if (t_radius < 0)
		t_radius = 0;
	if (t_radius > MAXUINT2)
		t_radius = MAXUINT2;
	if ((uint2)t_radius == roundradius)
		return;
	roundradius = (uint2)t_radius;
	layer_redrawall();
}

////////////////////////////////////////////////////////////////////////////////

// [[ XT7A ]] The segmented control tag flags for the extension record.
#define SEGMENTED_EXTRA_RADIUS (1 << 0UL)

IO_stat MCSegmented::extendedsave(MCObjectOutputStream& p_stream, uint4 p_part)
{
	uint32_t t_flags, t_size;
	t_flags = 0;
	t_size = 0;
	if (roundradius != 0)
	{
		t_flags |= SEGMENTED_EXTRA_RADIUS;
		t_size += sizeof(uint2);
	}

	IO_stat t_stat;
	t_stat = p_stream . WriteTag(t_flags, t_size);
	if (t_stat == IO_NORMAL && (t_flags & SEGMENTED_EXTRA_RADIUS))
		t_stat = p_stream . WriteU16(roundradius);
	if (t_stat == IO_NORMAL)
		t_stat = MCGroup::extendedsave(p_stream, p_part);

	return t_stat;
}

IO_stat MCSegmented::extendedload(MCObjectInputStream& p_stream, uint32_t p_version, uint4 p_remaining)
{
	IO_stat t_stat;
	t_stat = IO_NORMAL;

	if (p_remaining > 0)
	{
		uint4 t_flags, t_length, t_header_length;
		t_stat = p_stream . ReadTag(t_flags, t_length, t_header_length);

		if (t_stat == IO_NORMAL)
			t_stat = p_stream . Mark();

		if (t_stat == IO_NORMAL && (t_flags & SEGMENTED_EXTRA_RADIUS))
		{
			uint16_t t_value;
			t_stat = p_stream . ReadU16(t_value);
			if (t_stat == IO_NORMAL)
				roundradius = t_value;
		}

		if (t_stat == IO_NORMAL)
			t_stat = p_stream . Skip(t_length);

		if (t_stat == IO_NORMAL)
			p_remaining -= t_length + t_header_length;
	}

	if (t_stat == IO_NORMAL)
		t_stat = MCGroup::extendedload(p_stream, p_version, p_remaining);

	return t_stat;
}

////////////////////////////////////////////////////////////////////////////////
