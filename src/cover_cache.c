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

#include <stdlib.h>
#include <string.h>
#include <stdbool.h>

typedef struct cover_node_t
{
	cover_data_t		 data;
	struct cover_node_t *p_next;
} cover_node_t;

typedef struct cover_cache_t
{
	cover_node_t *p_head;
	size_t		  i_size;
} cover_cache_t;

/*
Requerimientos:
- [x] Consultar si existe
- [x] Obtener cover
- [x] Agregar cover
- [x] Borrar cover
- [x] Borrar toda la lista

Clave: Cover URI (ruta local)
Valor: cover_data_t
*/

static cover_node_t *CreateCoverNode(const cover_data_t *data)
{
	cover_node_t *p_node = malloc(sizeof(cover_node_t));

	if (p_node == NULL)
		return NULL;

	p_node->data.psz_filepath = strdup(data->psz_filepath);
	p_node->data.psz_hash	  = strdup(data->psz_hash);
	p_node->data.psz_uri	  = strdup(data->psz_uri);
	p_node->data.psz_url	  = strdup(data->psz_url);

	p_node->p_next = NULL;

	if (!p_node->data.psz_filepath || !p_node->data.psz_hash || !p_node->data.psz_uri ||
		!p_node->data.psz_url)
	{
		free(p_node->data.psz_filepath);
		free(p_node->data.psz_hash);
		free(p_node->data.psz_uri);
		free(p_node->data.psz_url);

		return NULL;
	}

	return p_node;
}

static void FreeCoverNode(cover_node_t *p_node)
{
	if (!p_node)
		return;

	free(p_node->data.psz_filepath);
	free(p_node->data.psz_hash);
	free(p_node->data.psz_uri);
	free(p_node->data.psz_url);
	free(p_node);
}

cover_cache_t *DiscordRPC_CreateCoverCache(void)
{
	cover_cache_t *p_cache = malloc(sizeof(cover_cache_t));

	if (p_cache == NULL)
		return NULL;

	p_cache->p_head = NULL;
	p_cache->i_size = 0;

	return p_cache;
}

size_t DiscordRPC_GetCoverCacheSize(const cover_cache_t *p_cache)
{
	if (p_cache == NULL)
		return 0ULL;

	return p_cache->i_size;
}

void DiscordRPC_FreeCoverCache(cover_cache_t **p_cache)
{
	if ((*p_cache)->p_head != NULL)
	{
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

	free(*p_cache);
	*p_cache = NULL;
}

bool DiscordRPC_ExistsCoverData(const cover_cache_t *p_cache, const char *pcsz_uri)
{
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
	if (p_cache == NULL)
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
