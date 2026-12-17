/* librepo - A library providing (libcURL like) API to downloading repository
 * Copyright (C) 2026 Red Hat, Inc.
 *
 * Licensed under the GNU Lesser General Public License Version 2.1
 *
 * This library is free software; you can redistribute it and/or
 * modify it under the terms of the GNU Lesser General Public
 * License as published by the Free Software Foundation; either
 * version 2.1 of the License, or (at your option) any later version.
 *
 * This library is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE. See the GNU
 * Lesser General Public License for more details.
 *
 * You should have received a copy of the GNU Lesser General Public
 * License along with this library; if not, see <https://www.gnu.org/licenses/>.
 */

#ifndef __LR_CHECKSUM_INTERNAL_H__
#define __LR_CHECKSUM_INTERNAL_H__

#include <glib.h>
#include <openssl/evp.h>

#include "checksum.h"

G_BEGIN_DECLS

/** Create a digest context for the checksum type, or NULL on error. */
EVP_MD_CTX *
lr_checksum_ctx_new(LrChecksumType type, GError **err);

/** Feed the whole file to the context. Frees the context on error. */
gboolean
lr_checksum_ctx_update_fd(EVP_MD_CTX *ctx, int fd, GError **err);

/** Free the context and return its checksum (malloced), or NULL on error. */
char *
lr_checksum_ctx_final(EVP_MD_CTX *ctx, GError **err);

/** Like lr_checksum_fd_compare(), but if digest is not NULL, it is used as
 * the checksum of the file instead of reading the file. */
gboolean
lr_checksum_digest_cmp(LrChecksumType type,
                       int fd,
                       const char *expected,
                       const char *digest,
                       gboolean caching,
                       gboolean *matches,
                       gchar **calculated,
                       GError **err);

G_END_DECLS

#endif
