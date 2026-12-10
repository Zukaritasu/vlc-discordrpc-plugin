/*****************************************************************************
 * save_file.h: Discord Rich Presence plugin for VLC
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

#ifndef SAVE_FILE_H
#define SAVE_FILE_H

#include <stdbool.h>
#include <stdio.h>
#include <vlc_common.h>

typedef enum
{
	VERSION_NOT_COMPATIBLE = 1,
	SIGNATURE_NOT_MATCH
} save_file_error_t;

/**
 * @brief Appends the header file on the given file stream. This function leaves
 * the file cursor position on a place where is secure to start writing more
 * data.
 * @warning The function modifies file cursor position in order to append the
 * header.
 *
 * @param p_file Pointer to a file stream.
 * @return TRUE if header was set successfully, FALSE otherwise or if file
 * stream is NULL.
 */
bool DiscordRPC_SetHeaderOnFile(FILE *p_file);

/**
 * @brief Checks if the given file stream is a valid plugin save file.
 *
 * @param p_file Pointer to a file stream.
 * @param p_error_code Pointer to a `save_file_error_t` variable.
 * @return TRUE if it is valid, FALSE otherwise. When returns FALSE,
 * `p_error_code` is set to the final error code.
 */
bool DiscordRPC_IsElegibleFile(FILE *p_file, save_file_error_t *p_error_code);

/**
 * @brief Reports errors through VLC messages according to the error code
 * returned by some function related to save files.
 *
 * @param p_object Pointer to a `vlc_object_t`.
 * @param error_code Save file error code.
 */
void DiscordRPC_ReportErrorsOnSaveFileIfExists(vlc_object_t			  *p_object,
											   const save_file_error_t error_code);

#endif /* ifndef SAVE_FILE_H */
