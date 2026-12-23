/* libwmf ("ipa/ipa/clamp.h"): library for wmf conversion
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


#ifndef WMFIPA_IPA_CLAMP_H
#define WMFIPA_IPA_CLAMP_H

/* The sum or the difference of two values within this limit fits in an int.
 */
#define IPA_INT_LIMIT 536870912.0

/* A FreeType 26.6 size of 0x10000 pixels per em, which FreeType refuses.
 */
#define IPA_FT_SIZE_LIMIT 4194304.0

/* NaN becomes -limit.
 */
static double ipa_clamp (double value,double limit)
{	if (!(value > -limit)) return (-limit);
	if (value > limit) return (limit);

	return (value);
}

#endif /* ! WMFIPA_IPA_CLAMP_H */
