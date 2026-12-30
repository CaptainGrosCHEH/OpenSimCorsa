/*
 * Speed Dreams, a free and open source motorsport simulator.
 * Copyright (C) 2026 Xavier Del Campo Romero
 *
 * This program is free software; you can redistribute it and/or modify
 * it under the terms of the GNU General Public License as published by
 * the Free Software Foundation; either version 2 of the License, or
 * (at your option) any later version.
 */

#ifndef HTTP_DECLSPEC_H
#define HTTP_DECLSPEC_H

// DLL exported symbols declarator for Windows.
#ifdef _WIN32
# ifdef HTTP_DLL
#  define HTTP_API __declspec(dllexport)
# else
#  define HTTP_API __declspec(dllimport)
# endif
#else
# define HTTP_API
#endif

#endif
