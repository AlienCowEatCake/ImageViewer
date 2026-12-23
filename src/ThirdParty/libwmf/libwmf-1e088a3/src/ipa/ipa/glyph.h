/* libwmf ("ipa/ipa/glyph.h"): library for wmf conversion
   Copyright (C) 2000 - various; see CREDITS, ChangeLog, and sources

   The libwmf Library is free software; you can redistribute it and/or
   modify it under the terms of the GNU Library General Public License as
   published by the Free Software Foundation; either version 2 of the
   License, or (at your option) any later version.

   The libwmf Library is distributed in the hope that it will be useful,
   but WITHOUT ANY WARRANTY; without even the implied warranty of
   MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the GNU
   Library General Public License for more details.

   You should have received a copy of the GNU Library General Public
   License along with the libwmf Library; see the file COPYING.  If not,
   write to the Free Software Foundation, Inc., 59 Temple Place - Suite 330,
   Boston, MA 02111-1307, USA.  */


#ifndef WMFIPA_IPA_GLYPH_H
#define WMFIPA_IPA_GLYPH_H

#include FT_OUTLINE_H

/* Loads and renders the glyph of c into face->glyph, unless its transformed outline is wider or
 * taller than the image. Returns 0 if the glyph was rendered.
 */
static int ipa_render_glyph (FT_Face face,FT_ULong c,unsigned int image_width,unsigned int image_height)
{	FT_BBox cbox;

	if (FT_Load_Char (face,c,FT_LOAD_DEFAULT)) return (-1);

	if (face->glyph->format == FT_GLYPH_FORMAT_OUTLINE)
	{	FT_Outline_Get_CBox (&(face->glyph->outline),&cbox);

		if (((double) cbox.xMax - (double) cbox.xMin > 64.0 * image_width )
		 || ((double) cbox.yMax - (double) cbox.yMin > 64.0 * image_height)) return (-1);
	}

	if (FT_Render_Glyph (face->glyph,FT_RENDER_MODE_NORMAL)) return (-1);

	return (0);
}

#endif /* ! WMFIPA_IPA_GLYPH_H */
