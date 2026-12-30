/*
 * Speed Dreams, a free and open source motorsport simulator.
 * Copyright (C) 2024 Xavier Del Campo Romero
 *
 * This program is free software; you can redistribute it and/or modify
 * it under the terms of the GNU General Public License as published by
 * the Free Software Foundation; either version 2 of the License, or
 * (at your option) any later version.
 */

#ifndef unzip_H
#define unzip_H

// DLL exported symbols declarator for Windows.
#ifdef _WIN32
# ifdef ZIP_DLL
#  define ZIP_API __declspec(dllexport)
# else
#  define ZIP_API __declspec(dllimport)
# endif
#else
# define ZIP_API
#endif

#include <minizip/unzip.h>
#include <fstream>
#include <string>

class ZIP_API unzip
{
public:
    unzip(const std::string &src, const std::string &dst,
        const std::string &dir);
    ~unzip();
    int run() const;

private:
    int once() const;
    int next(bool &end) const;
    int extract(const std::string &path) const;
    int filename(std::string &out) const;
    const std::string &src, &dst, &dir;
    const unzFile f;
};

#endif
