/* libwmf ("ipa/fig/font.h"): library for wmf conversion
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


static PS_to_FIG PSFontNo[35] = {
	{ "Times-Roman",			 0 },
	{ "Times-Italic",			 1 },
	{ "Times-Bold",				 2 },
	{ "Times-BoldItalic",			 3 },
	{ "AvantGarde-Book",			 4 },
	{ "AvantGarde-BookOblique",		 5 },
	{ "AvantGarde-Demi",			 6 },
	{ "AvantGarde-DemiOblique",		 7 },
	{ "Bookman-Light",			 8 },
	{ "Bookman-LightItalic",		 9 },
	{ "Bookman-Demi",			10 },
	{ "Bookman-DemiItalic",			11 },
	{ "Courier",				12 },
	{ "Courier-Oblique",			13 },
	{ "Courier-Bold",			14 },
	{ "Courier-BoldOblique",		15 },
	{ "Helvetica",				16 },
	{ "Helvetica-Oblique",			17 },
	{ "Helvetica-Bold",			18 },
	{ "Helvetica-BoldOblique",		19 },
	{ "Helvetica-Narrow",			20 },
	{ "Helvetica-Narrow-Oblique",		21 },
	{ "Helvetica-Narrow-Bold",		22 },
	{ "Helvetica-Narrow-BoldOblique",	23 },
	{ "NewCenturySchlbk-Roman",		24 },
	{ "NewCenturySchlbk-Italic",		25 },
	{ "NewCenturySchlbk-Bold",		26 },
	{ "NewCenturySchlbk-BoldItalic",	27 },
	{ "Palatino-Roman",			28 },
	{ "Palatino-Italic",			29 },
	{ "Palatino-Bold",			30 },
	{ "Palatino-BoldItalic",		31 },
	{ "Symbol",				32 },
	{ "ZapfChancery-MediumItalic",		33 },
	{ "ZapfDingbats",			34 }};

/* A FIG string ends at \001 and at the end of the line, so byte 1 is dropped, and a backslash and
 * every other byte outside printable ASCII is written as an escape.
 */
static void fig_text_write (wmfAPI* API,wmfStream* out,const char* str)
{	unsigned char c;

	for (; *str; str++)
	{	c = (unsigned char) (*str);
		if (c == 1) continue;
		if (c == '\\') wmf_stream_printf (API,out,"\\\\");
		else if ((c < 0x20) || (c > 0x7e)) wmf_stream_printf (API,out,"\\%03o",(unsigned int) c);
		else wmf_stream_printf (API,out,"%c",c);
	}
}

static void wmf_fig_draw_text (wmfAPI* API,wmfDrawText_t* draw_text)
{	wmf_fig_t* ddata = WMF_FIG_GetData (API);

	wmfStream* out = ddata->out;

	wmfFont* font = 0;

	figPoint pt;

	const char* ps_name = 0;

	float theta;

	int i;
	int fig_font;
	int sub_type;
	int pen_style = 0;

	unsigned int size;
	unsigned int length;
	unsigned int font_flags;

	unsigned long pen_color;
	unsigned long height;

	WMF_DEBUG (API,"~~~~~~~~wmf_[fig_]draw_text");

	if (out == 0) return;

	font = WMF_DC_FONT (draw_text->dc);

	height = (unsigned long) ipa_clamp (draw_text->font_height,IPA_INT_LIMIT);

	/* In radians: */
	theta = (float) (WMF_TEXT_ANGLE (font));

	ddata->depth -= ddata->ddec;

	size = fig_height_points (API,height);

	pt = fig_translate (API,draw_text->pt);

	length = 0;
	
	wmf_stream_printf (API,out,"# wmf_[fig_]draw_text\n");

	pen_color = wmf_ipa_color_index (API,WMF_DC_TEXTCOLOR (draw_text->dc));
	
	fig_font = -1; /* Default. */
	ps_name = WMF_FONT_PSNAME (font);
	if (ps_name)
	{
		for (i = 0; i < 35; i++)
		{	if (strcmp (ps_name,PSFontNo[i].PS_FontName) == 0)
			{	fig_font = PSFontNo[i].FIG_FontNumber;
			}
		}
	}

	sub_type = 0; /* Left justified for now; interpreter should do rest... */
	
	font_flags = 0x4; /* PostScript font for now */
	
	wmf_stream_printf (API,out,
		"%d %d %lu %d %d %d %u %f %u %lu %u %d %d ",
		O_TEXT,
		sub_type,
		pen_color,
		ddata->depth,
		pen_style,
		fig_font,
		size,
		theta,
		font_flags,
		height,
		length,
		pt.x,
		pt.y);

	fig_text_write (API,out,draw_text->str);
	wmf_stream_printf (API,out,"\\001\n");

	wmf_stream_printf (API,out,"# end draw_text\n");
}

