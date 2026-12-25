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
// control). It draws only its fill and label; the parent draws the chrome.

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
#include "group.h"
#include "card.h"
#include "button.h"
#include "segmented.h"
#include "segmentctl.h"
#include "mcerror.h"
#include "util.h"
#include "font.h"
#include "redraw.h"
#include "context.h"

#include "globals.h"
#include "exec.h"

////////////////////////////////////////////////////////////////////////////////

MCPropertyInfo MCSegmentCtl::kProperties[] =
{
	// The text of a segment is its label (or name if it has no label), so
	// that `put <segment ref>` evaluates to the segment's caption.
	DEFINE_RW_OBJ_PROPERTY(P_TEXT, String, MCSegmentCtl, Text)
};

MCObjectPropertyTable MCSegmentCtl::kPropertyTable =
{
	&MCButton::kPropertyTable,
	sizeof(kProperties) / sizeof(kProperties[0]),
	&kProperties[0],
};

////////////////////////////////////////////////////////////////////////////////

MCSegmentCtl::MCSegmentCtl() : MCButton()
{
	// A segment is a flat cell: the parent supplies border and 3d chrome.
	// F_ARM_MODE / F_HILITE_MODE are the masks; F_ARM_BORDER etc are
	// values within those fields. F_TRAVERSAL_ON is stripped so a segment
	// never takes keyboard focus - its hilite is selection, not focus.
	flags &= ~(F_SHOW_BORDER | F_3D | F_SHADOW | F_HILITE_MODE
	           | F_ARM_MODE | F_SHARED_HILITE | F_TRAVERSAL_ON);
}

MCSegmentCtl::MCSegmentCtl(const MCSegmentCtl &sref) : MCButton(sref)
{
}

MCSegmentCtl::~MCSegmentCtl()
{
}

Chunk_term MCSegmentCtl::gettype() const
{
	return CT_SEGMENT;
}

const char *MCSegmentCtl::gettypestring()
{
	return MCsegmentstring;
}

////////////////////////////////////////////////////////////////////////////////

void MCSegmentCtl::setselected(bool p_selected)
{
	// resethilite keeps the bdata set-flag (what 'the hilite' reads) and
	// CS_HILITED (what draw() reads) in step, and redraws.
	resethilite(0, p_selected);
}

////////////////////////////////////////////////////////////////////////////////

Boolean MCSegmentCtl::mfocus(int2 x, int2 y)
{
	// Track the armed look while the mouse is held down over the segment.
	if (state & CS_MFOCUSED)
	{
		bool t_inside;
		t_inside = MCU_point_in_rect(rect, x, y);
		if (t_inside != ((state & CS_ARMED) != 0))
		{
			if (t_inside)
				state |= CS_ARMED;
			else
				state &= ~CS_ARMED;
			layer_redrawall();
		}
	}
	return MCControl::mfocus(x, y);
}

void MCSegmentCtl::munfocus()
{
	if (state & CS_MFOCUSED)
	{
		state &= ~(CS_MFOCUSED | CS_ARMED);
		layer_redrawall();
	}
}

Boolean MCSegmentCtl::mdown(uint2 which)
{
	if (state & CS_MFOCUSED)
		return False;
	state |= CS_MFOCUSED;
	if (!(flags & F_DISABLED))
	{
		state |= CS_ARMED;
		layer_redrawall();
	}
	message_with_args(MCM_mouse_down, which);
	return True;
}

Boolean MCSegmentCtl::mup(uint2 which, bool p_release)
{
	if (!(state & CS_MFOCUSED))
		return False;

	bool t_clicked;
	t_clicked = (state & CS_ARMED) != 0 && (flags & F_DISABLED) == 0;

	state &= ~(CS_MFOCUSED | CS_ARMED);

	if (t_clicked)
	{
		// Select this segment exclusively within the parent control.
		setselected(true);
		if (parent != NULL && parent->gettype() == CT_SEGMENTED)
			static_cast<MCSegmented *>(parent)->unhilitesiblings(this);
	}

	layer_redrawall();
	message_with_args(MCM_mouse_up, which);

	if (t_clicked)
	{
		MCAutoValueRef t_longname;
		if (names(P_LONG_NAME, &t_longname))
			message_with_valueref_args(MCM_segment_clicked, *t_longname);
	}
	return True;
}

Boolean MCSegmentCtl::doubledown(uint2 which)
{
	return False;
}

Boolean MCSegmentCtl::doubleup(uint2 which)
{
	return False;
}

////////////////////////////////////////////////////////////////////////////////

void MCSegmentCtl::draw(MCDC *dc, const MCRectangle &p_dirty, bool p_isolated, bool p_sprite)
{
	MCRectangle dirty;
	dirty = MCU_intersect_rect(p_dirty, rect);
	if (dirty.width == 0 || dirty.height == 0)
		return;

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

	dc->save();
	dc->cliprect(dirty);

	// The selected or pressed segment fills its cell; unselected segments
	// let the parent background show through, unless they carry their own
	// background color.
	if (state & CS_HILITED || state & CS_ARMED)
	{
		uint2 i;
		if (getcindex(DI_HILITE, i) || getpindex(DI_HILITE, i))
			setforeground(dc, DI_HILITE, False);
		else
			dc->setforeground(MCaccentcolor);
		dc->fillrect(rect);
	}
	else if (flags & F_OPAQUE)
	{
		uint2 i;
		if (getcindex(DI_BACK, i) || getpindex(DI_BACK, i))
		{
			setforeground(dc, DI_BACK, False);
			dc->fillrect(rect);
		}
	}

	// Centered label (or name when the segment has no label).
	MCStringRef t_text;
	t_text = getlabeltext();

	if (t_text != nil && !MCStringIsEmpty(t_text))
	{
		int32_t fascent, fdescent, twidth;
		fascent = MCFontGetAscent(m_font);
		fdescent = MCFontGetDescent(m_font);
		twidth = MCFontMeasureText(m_font, t_text,
		                         getstack()->getdevicetransform());

		int2 sx, sy;
		sx = rect.x + (rect.width - twidth) / 2;
		sy = rect.y + (rect.height - (fascent + fdescent)) / 2 + fascent;

		// setforeground(DI_FORE) greys out automatically when F_DISABLED.
		// [[ XT7A ]] A lit segment fills with the accent: its label is white.
		if (state & (CS_HILITED | CS_ARMED) && (flags & F_DISABLED) == 0)
			dc->setforeground(dc->getwhite());
		else
			setforeground(dc, DI_FORE, False);
		drawdirectionaltext(dc, sx, sy, t_text, m_font);
	}

	dc->restore();

	if (!p_isolated)
	{
		dc->end();

		if (getstate(CS_SELECTED))
			drawselected(dc);
	}
}

////////////////////////////////////////////////////////////////////////////////

MCControl *MCSegmentCtl::findnum(Chunk_term type, uint2 &num)
{
	if ((type == CT_SEGMENT || type == CT_LAYER) && num-- == 0)
		return this;
	return NULL;
}

MCControl *MCSegmentCtl::findname(Chunk_term type, MCNameRef p_name)
{
	if ((type == CT_SEGMENT || type == CT_LAYER) &&
	        MCU_matchname(p_name, gettype(), getname()))
		return this;
	return NULL;
}

Boolean MCSegmentCtl::count(Chunk_term type, MCObject *stop, uint2 &num)
{
	if (type == CT_SEGMENT || type == CT_LAYER)
		num++;
	if (stop == this)
		return True;
	return False;
}

////////////////////////////////////////////////////////////////////////////////

IO_stat MCSegmentCtl::load(IO_handle stream, uint32_t version)
{
	IO_stat t_stat;
	t_stat = MCButton::load(stream, version);
	// Segments never take keyboard focus - keep the bit clear even if a
	// stack was saved with it set.
	flags &= ~F_TRAVERSAL_ON;
	return t_stat;
}

////////////////////////////////////////////////////////////////////////////////

MCControl *MCSegmentCtl::clone(Boolean attach, Object_pos p, bool invisible)
{
	MCSegmentCtl *newsegment = new MCSegmentCtl(*this);
	if (attach)
		newsegment->attach(p, invisible);
	return newsegment;
}

////////////////////////////////////////////////////////////////////////////////

void MCSegmentCtl::GetText(MCExecContext &ctxt, MCStringRef &r_text)
{
	MCStringRef t_text;
	t_text = getlabeltext();
	r_text = MCValueRetain(t_text != nil ? t_text : kMCEmptyString);
}

void MCSegmentCtl::SetText(MCExecContext &ctxt, MCStringRef p_text)
{
	MCValueAssign(label, p_text);
	flags |= F_LABEL;
	layer_redrawall();
}

////////////////////////////////////////////////////////////////////////////////
