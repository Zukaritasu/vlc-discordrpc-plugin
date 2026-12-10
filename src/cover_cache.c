/*****************************************************************************
 * cover_cache.c: Discord Rich Presence plugin for VLC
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

#include "cover_cache.h"

#include <stddef.h>
#include <stdlib.h>
#include <string.h>
#include <stdbool.h>
#include <stdio.h>
#include <sys/stat.h>
#include <sys/types.h>

#include <vlc_common.h>
#include <vlc_fs.h>

#include "path.h"
#include "save_file.h"

/*
 * Determines the amount of attributes will be read/written of a `cover_data_t` structure.
 * Because of that, this macro must match the exact amount of attributes the `cover_data_t`
 * structure currently has.
 */
#define COVER_DATA_ATTRIBUTES_LENGTH 4

typedef struct cover_node_t
{
	cover_data_t		 data;
	struct cover_node_t *p_next;
} cover_node_t;

typedef struct cover_cache_t
{
	vlc_object_t *p_object;
	cover_node_t *p_head;
	size_t		  i_size;
} cover_cache_t;

static inline char *GetCoverFilePath(void)
{
	return multibyte_append_to_plugin_path(1, "covers.bin");
}

static bool HasAllAttributes(char *const *const p_node_attributes)
{
	if (!p_node_attributes)
		return false;

	for (int i = 0; i < COVER_DATA_ATTRIBUTES_LENGTH; i++)
	{
		if (!p_node_attributes[i])
			return false;
	}

	return true;
}

/*
 * Parameter: expects an array of pointers to char, which are each attribute of the cover.
 */
static void FreeCoverAttributes(char *const *const p_cover_attributes)
{
	if (!p_cover_attributes)
		return;

	for (int i = 0; i < COVER_DATA_ATTRIBUTES_LENGTH; i++)
	{
		free(p_cover_attributes[i]);
	}
}

/*
 * Gets data of previous saved covers and adds them to the cache.
 */
static void RetrieveCovers(cover_cache_t *p_cache, const char *p_filepath)
{
	if (!p_cache || !p_filepath)
		return;

	FILE			 *p_cover_file	  = vlc_fopen(p_filepath, "rb");
	size_t			  i_data_size	  = 0;
	off_t			  i_read_bytes	  = 0;
	cover_data_t	  data			  = { 0 };
	struct stat		  st			  = { 0 };
	char			**p_objects		  = (char **)&data;
	save_file_error_t file_error_code = 0;

	if (!p_cover_file)
		return;

	/* checks whether file has bytes or not. */
	if (vlc_stat(p_filepath, &st) || st.st_size == 0)
	{
		goto end;
	}

	if (!DiscordRPC_IsElegibleFile(p_cover_file, &file_error_code))
	{
		DiscordRPC_ReportErrorsOnSaveFileIfExists(p_cache->p_object, file_error_code);
		goto end;
	}

	while (i_read_bytes < st.st_size && i_read_bytes >= 0) /* '>= 0' for -1 checking. */
	{
		for (int i = 0; i < COVER_DATA_ATTRIBUTES_LENGTH; i++)
		{
			fread(&i_data_size, sizeof(i_data_size), 1, p_cover_file);
			i_read_bytes = ftell(p_cover_file);

			p_objects[i] = malloc(sizeof(*p_objects[i]) * i_data_size);

			if (!p_objects[i])
			{
				FreeCoverAttributes(p_objects);

				goto end;
			}

			fread(p_objects[i], sizeof *p_objects[i], i_data_size, p_cover_file);
			i_read_bytes = ftell(p_cover_file);

			p_objects[i][i_data_size - 1] = '\0';
		}

		DiscordRPC_AddCoverData(p_cache, &data);

		FreeCoverAttributes(p_objects);
		memset(&data, 0, sizeof(data));
	}

end:
	fclose(p_cover_file);
}

/*
 * Saves the items on cache to a binary save file.
 */
static bool SaveCacheToFile(const cover_cache_t *p_cache, const char *p_filepath)
{
	if (!p_cache || !p_filepath)
	{
		return false;
	}

	{
		struct stat st;
		char	   *p_base_directory = get_base_plugin_directory();

		if (p_base_directory)
		{
			if (vlc_stat(p_base_directory, &st))
			{
				vlc_mkdir(p_base_directory, 0750);
			}

			free(p_base_directory);
		}
	}

	char		**p_objects			  = NULL;
	FILE		 *p_binary_cache_file = vlc_fopen(p_filepath, "wb");
	cover_node_t *p_actual			  = p_cache->p_head;
	size_t		  i_size;

	if (!p_binary_cache_file)
		return false;

	if (!DiscordRPC_SetHeaderOnFile(p_binary_cache_file))
	{
		fclose(p_binary_cache_file);
		return false;
	}

	while (p_actual != NULL)
	{
		p_objects = (char **)&p_actual->data;
		if (HasAllAttributes(p_objects))
		{
			for (int i = 0; i < COVER_DATA_ATTRIBUTES_LENGTH; i++)
			{
				i_size = strlen(p_objects[i]) + 1; // including null byte.
				fwrite(&i_size, sizeof i_size, 1, p_binary_cache_file);
				fwrite(p_objects[i], sizeof *p_objects[i], i_size, p_binary_cache_file);
			}
		}

		p_actual = p_actual->p_next;
	}

	fclose(p_binary_cache_file);
	return true;
}

static cover_node_t *CreateCoverNode(const cover_data_t *const p_data)
{
	if (!p_data)
		return NULL;

	cover_node_t *p_node = malloc(sizeof(cover_node_t));

	if (p_node == NULL)
		return NULL;

	p_node->data   = (cover_data_t){ 0 };
	p_node->p_next = NULL;

	char **const p_node_attributes = (char **const)&p_node->data;
	char **const p_data_attributes = (char **const)p_data;

	for (int i = 0; i < COVER_DATA_ATTRIBUTES_LENGTH; i++)
	{
		if (!p_data_attributes[i])
		{
			goto fail;
		}

		p_node_attributes[i] = strdup(p_data_attributes[i]);

		if (!p_node_attributes[i])
		{
			goto fail;
		}
	}

	return p_node;

fail:
	FreeCoverAttributes(p_node_attributes);
	free(p_node);

	return NULL;
}

static void FreeCoverNode(cover_node_t *p_node)
{
	if (!p_node)
		return;

	FreeCoverAttributes((char **)&p_node->data);
	free(p_node);
}

cover_cache_t *DiscordRPC_CreateCoverCache(vlc_object_t *p_object)
{
	cover_cache_t *p_cache = malloc(sizeof(cover_cache_t));
	struct stat	   st	   = { 0 };
	char		  *p_covers_file_path;

	if (p_cache == NULL)
		return NULL;

	p_cache->p_object = p_object;
	p_cache->p_head	  = NULL;
	p_cache->i_size	  = 0;

	p_covers_file_path = GetCoverFilePath();

	/* If file has bytes inside. */
	if (p_covers_file_path && vlc_stat(p_covers_file_path, &st) == 0 && st.st_size != 0)
	{
		RetrieveCovers(p_cache, p_covers_file_path);
	}

	free(p_covers_file_path);

	return p_cache;
}

size_t DiscordRPC_GetCoverCacheSize(const cover_cache_t *p_cache)
{
	if (p_cache == NULL)
		return 0;

	return p_cache->i_size;
}

void DiscordRPC_FreeCoverCache(cover_cache_t **p_cache)
{
	if (!p_cache || !(*p_cache))
	{
		return;
	}

	char	   *p_covers_file_path = GetCoverFilePath();
	struct stat st;

	if ((*p_cache)->p_head != NULL)
	{
		SaveCacheToFile(*p_cache, p_covers_file_path);

		cover_node_t *p_actual_node = (*p_cache)->p_head, *p_next_node = p_actual_node->p_next;

		/* Free all nodes from the cache before freeing the cache. */
		do
		{
			FreeCoverNode(p_actual_node);

			p_actual_node = p_next_node;

			if (p_actual_node != NULL)
				p_next_node = p_actual_node->p_next;
		} while (p_actual_node != NULL);
	}
	else
	{
		if (vlc_stat(p_covers_file_path, &st) == 0 && remove(p_covers_file_path))
		{
			fclose(vlc_fopen(p_covers_file_path, "wb"));
		}
	}

	free(*p_cache);
	free(p_covers_file_path);

	*p_cache = NULL;
}

bool DiscordRPC_ExistsCoverData(const cover_cache_t *p_cache, const char *pcsz_uri)
{
	if (!p_cache || !pcsz_uri)
	{
		return false;
	}

	cover_node_t *p_node_target = p_cache->p_head;

	while (p_node_target != NULL)
	{
		if (p_node_target->data.psz_uri != NULL &&
			strcmp(p_node_target->data.psz_uri, pcsz_uri) == 0)
		{
			return true;
		}

		p_node_target = p_node_target->p_next;
	}

	return false;
}

const cover_data_t *DiscordRPC_GetCoverData(const cover_cache_t *p_cache, const char *pcsz_uri)
{
	if (p_cache == NULL || pcsz_uri == NULL)
		return NULL;

	cover_node_t *p_node_target = p_cache->p_head;

	while (p_node_target != NULL)
	{
		if (p_node_target->data.psz_uri != NULL &&
			strcmp(p_node_target->data.psz_uri, pcsz_uri) == 0)
		{
			return &p_node_target->data;
		}

		p_node_target = p_node_target->p_next;
	}

	return NULL;
}

bool DiscordRPC_AddCoverData(cover_cache_t *p_cache, const cover_data_t *p_cover)
{
	if (p_cache == NULL || p_cover == NULL)
		return false;

	cover_node_t *p_new_cover_node = CreateCoverNode(p_cover);

	if (p_new_cover_node == NULL)
		return false;

	if (p_cache->p_head != NULL)
	{
		p_new_cover_node->p_next = p_cache->p_head;
	}

	p_cache->p_head = p_new_cover_node;
	p_cache->i_size++;

	return true;
}

bool DiscordRPC_RemoveCoverData(cover_cache_t *p_cache, const char *pcsz_uri)
{
	if (p_cache == NULL || pcsz_uri == NULL || p_cache->p_head == NULL)
		return false;

	cover_node_t *p_target_node = p_cache->p_head, *p_before_target_node = NULL;
	bool		  b_node_found = false;

	while (p_target_node != NULL)
	{
		if (p_target_node->data.psz_uri != NULL &&
			strcmp(p_target_node->data.psz_uri, pcsz_uri) == 0)
		{
			b_node_found = true;
			break;
		}

		p_before_target_node = p_target_node;
		p_target_node		 = p_target_node->p_next;
	}

	if (!b_node_found)
		return false;

	if (p_target_node == p_cache->p_head)
	{
		p_cache->p_head = p_target_node->p_next;
	}
	else
	{
		p_before_target_node->p_next = p_target_node->p_next;
	}

	FreeCoverNode(p_target_node);
	p_cache->i_size--;

	return true;
}
