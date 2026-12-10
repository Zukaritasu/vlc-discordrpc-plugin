/*****************************************************************************
 * save_file.c: Discord Rich Presence plugin for VLC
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

#include "save_file.h"
#include "version.h"
#include <stddef.h>
#include <stdint.h>
#include <string.h>

#define SAVE_FILE_SIGNATURE		   "VZS"
#define SAVE_FILE_SIGNATURE_LENGTH (sizeof(SAVE_FILE_SIGNATURE))

/* Temporal solution */
#define MINIMUM_COMPATIBLE_VERSION_MAJOR 1
#define MINIMUM_COMPATIBLE_VERSION_MINOR 2
#define MINIMUM_COMPATIBLE_VERSION_PATCH 2

#define IS_FILE_VERSION_COMPATIBLE(p_version)                                                      \
	((p_version) && ((p_version)->i_major > MINIMUM_COMPATIBLE_VERSION_MAJOR ||                    \
					 (p_version)->i_minor > MINIMUM_COMPATIBLE_VERSION_MINOR ||                    \
					 (p_version)->i_patch > MINIMUM_COMPATIBLE_VERSION_PATCH))

struct save_file_header
{
	char			 signature[SAVE_FILE_SIGNATURE_LENGTH];
	plugin_version_t version_number;
};

bool DiscordRPC_SetHeaderOnFile(FILE *p_file)
{
	if (!p_file)
	{
		return false;
	}

	struct save_file_header header = { .signature	   = SAVE_FILE_SIGNATURE,
									   .version_number = { VLC_DISCORDRPC_VERSION_MAJOR,
														   VLC_DISCORDRPC_VERSION_MINOR,
														   VLC_DISCORDRPC_VERSION_PATCH } };

	rewind(p_file);
	/*
	 * !!!!WARNING!!!!
	 * This header is going to be written in the save file but not gonna be used for now...
	 */
	fwrite(&header, sizeof(header), 1, p_file);
	const size_t i_bytes_written = ftell(p_file);

	return i_bytes_written == sizeof(header);
}

bool DiscordRPC_IsElegibleFile(FILE *p_file, save_file_error_t *p_error_code)
{
	if (!p_file || !p_error_code)
	{
		return false;
	}

	struct save_file_header header = { 0 };

	fread(&header, sizeof header, 1, p_file);
	header.signature[SAVE_FILE_SIGNATURE_LENGTH - 1] = '\0';

	/*
	 * !!!!WARNING!!!!
	 * The header information is not used for now...
	 */
	if (strcmp(header.signature, SAVE_FILE_SIGNATURE) != 0)
	{
		*p_error_code = SIGNATURE_NOT_MATCH;
		return false;
	}

	if (!IS_FILE_VERSION_COMPATIBLE(&header.version_number))
	{
		*p_error_code = VERSION_NOT_COMPATIBLE;
		return false;
	}

	return true;
}

void DiscordRPC_ReportErrorsOnSaveFileIfExists(vlc_object_t			  *p_object,
											   const save_file_error_t error_code)
{
	if (!p_object)
	{
		return;
	}

	switch (error_code)
	{
	case VERSION_NOT_COMPATIBLE:
		msg_Err(p_object,
				"Save file content cannot be read because its version is not compatible.");
		break;
	case SIGNATURE_NOT_MATCH:
		msg_Err(p_object, "Signature on save file does not match.");
		break;
	}
}
