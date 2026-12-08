/*****************************************************************************
 * version.h: Discord Rich Presence plugin for VLC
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

#ifndef VERSION_H
#define VERSION_H

#define VLC_DISCORDRPC_VERSION_MAJOR 1
#define VLC_DISCORDRPC_VERSION_MINOR 2
#define VLC_DISCORDRPC_VERSION_PATCH 2

#ifdef VERSION_DECLARATION

#include <stdint.h>
#include <stdbool.h>

typedef struct
{
	uint16_t i_major;
	uint16_t i_minor;
	uint16_t i_patch;
} plugin_version_t;

/**
 * @brief Checks whether given version is same as the current one.
 *
 * @param p_version Pointer to a version structure.
 * @return TRUE if it's equal, FALSE if it's not equal or `p_version` is NULL.
 */
bool is_version_correct(const plugin_version_t *const p_version);

#endif /* ifdef VERSION_DECLARATION */

#endif /* ifndef VERSION_H */
