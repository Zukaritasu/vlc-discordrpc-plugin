/*****************************************************************************
 * version.c: Discord Rich Presence plugin for VLC
 *****************************************************************************
 * Copyright (C) 2026 Zukaritasu
 *
 * Authors: Victor Barrientos <victorbarrientos.dev@gmail.com>
 *
 * This program is free software; you can redistribute it and/or modify it
 * under the terms of the GNU General Public License as published by the Free
 * Software Foundation; either version 2 of the License, or (at your option)
 * any later version.
 *
 * This program is distributed in the hope that it will be useful, but WITHOUT
 * ANY WARRANTY; without even the implied warranty of MERCHANTABILITY or
 * FITNESS FOR A PARTICULAR PURPOSE. See the GNU General Public License for
 * more details.
 *****************************************************************************/

#define VERSION_DECLARATION
#include "version.h"

bool is_version_correct(const plugin_version_t *const p_version)
{
	if (!p_version)
	{
		return false;
	}

	const plugin_version_t actual_version = { VLC_DISCORDRPC_VERSION_MAJOR,
											  VLC_DISCORDRPC_VERSION_MINOR,
											  VLC_DISCORDRPC_VERSION_PATCH };

	return (p_version->i_major == actual_version.i_major &&
			p_version->i_minor == actual_version.i_minor &&
			p_version->i_patch == actual_version.i_patch);
}
