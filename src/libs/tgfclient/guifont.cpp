/***************************************************************************
                         guifont.cpp -- GLTT fonts management
                             -------------------
    created              : Fri Aug 13 22:19:09 CEST 1999
    copyright            : (C) 1999 by Eric Espie
    email                : torcs@free.fr
 ***************************************************************************/

/***************************************************************************
 *                                                                         *
 *   This program is free software; you can redistribute it and/or modify  *
 *   it under the terms of the GNU General Public License as published by  *
 *   the Free Software Foundation; either version 2 of the License, or     *
 *   (at your option) any later version.                                   *
 *                                                                         *
 ***************************************************************************/

/* This font manipulation is based on Brad Fish's glFont format and code.  */
/* http://www.netxs.net/bfish/news.html                                    */

#include <portability.h>
#include <SDL2/SDL.h>
#include <SDL2/SDL_ttf.h>
#include <SDL2/SDL_opengl.h>

#include <cerrno>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <stdexcept>
#include <string>

#if defined(__FreeBSD__) || defined(__APPLE__)
#include <machine/endian.h>
#endif

#ifdef LINUX
#include <endian.h>
#endif

#include "tgfclient.h"
#include "translation.h"

#include "guifont.h"


static char buf[1024];
/* Rendering fonts with their original size and resolution makes them look
 * blurry. To solve this, fonts are rendered with a larger font size. Then,
 * the OpenGL quads are reduced by this factor to compensate. */
static const float scale_factor = 2.0;

GfuiFontClass *gfuiFont[GFUI_FONT_NB];
const char *keySize[4] = { "size big", "size large", "size medium", "size small" };


static void gfuiReleaseAtlas();

#if !defined(_WIN32) && !defined(__HAIKU__)
#if BYTE_ORDER == BIG_ENDIAN
void swap32(unsigned int *p, unsigned int size)
{
	unsigned int i, t;
	for (i = 0; i < size; i += 4) {
		t = (unsigned int) *p;
		*p = (t & 0xff000000U) >> 24;
		*p |= (t & 0x00ff0000U) >> 8;
		*p |= (t & 0x0000ff00U) << 8;
		*p |= (t & 0x000000ffU) << 24;
		p++;
	}
}
#endif
#endif

void gfuiFreeFonts(void)
{
	GfuiFontClass* font;
	for ( int I = 0; I < GFUI_FONT_NB; I++)
	{
		font = gfuiFont[I];
		delete font;
	}

	gfuiReleaseAtlas();
	TTF_Quit();
}

void gfuiLoadFonts(void)
{
	void *param;
	int	size;
	int	i;
	int nFontId;

	if (TTF_Init())
		throw std::runtime_error("TTF_Init failed: "
			+ std::string(TTF_GetError()));

	param = GfParmReadFileLocal(GFSCR_CONF_FILE, GFPARM_RMODE_STD | GFPARM_RMODE_CREAT);

	snprintf(buf, sizeof(buf), "%sdata/fonts/%s", GfDataDir(),
			 GfuiGetTranslatedText(param, "Menu Font TrueType", "name",
				"Jura/Jura-DemiBold.ttf"));
	GfLogTrace("Loading font 'Menu Font' from %s : Sizes", buf);
	nFontId = GFUI_FONT_BIG;
	for(i = 0; i < 4; i++, nFontId++) {
		size = (int)GfParmGetNum(param, "Menu Font TrueType", keySize[i],
			(char*)NULL, 10.0);
		GfLogTrace(" %d,", size);
		gfuiFont[nFontId] = new GfuiFontClass(buf, size);
	}
	GfLogTrace("\n");

	snprintf(buf, sizeof(buf), "%sdata/fonts/%s", GfDataDir(),
			 GfuiGetTranslatedText(param, "Console Font TrueType", "name",
				"LiberationSans/LiberationSans-Bold.ttf"));
	GfLogTrace("Loading font 'Console Font' from %s : Sizes", buf);
	nFontId = GFUI_FONT_BIG_C;
	for(i = 0; i < 4; i++, nFontId++) {
		size = (int)GfParmGetNum(param, "Console Font TrueType", keySize[i],
			(char*)NULL, 10.0);
		GfLogTrace(" %d,", size);
		gfuiFont[nFontId] = new GfuiFontClass(buf, size);
	}
	GfLogTrace("\n");

	snprintf(buf, sizeof(buf), "%sdata/fonts/%s", GfDataDir(),
			 GfuiGetTranslatedText(param, "Text Font TrueType", "name",
				"DroidSans/DroidSans.ttf"));
	GfLogTrace("Loading font 'Text Font' from %s : Sizes", buf);
	nFontId = GFUI_FONT_BIG_T;
	for(i = 0; i < 4; i++, nFontId++) {
		size = (int)GfParmGetNum(param, "Text Font TrueType", keySize[i],
			(char*)NULL, 10.0);
		GfLogTrace(" %d,", size);
		gfuiFont[nFontId] = new GfuiFontClass(buf, size);
	}
	GfLogTrace("\n");

	GfParmReleaseHandle(param);
}

GfuiFontClass::GfuiFontClass(const char *FileName, int size) :
	font(TTF_OpenFont(FileName, size))
{
	if (!font)
		throw std::runtime_error("TTF_OpenFont failed: "
			+ std::string(TTF_GetError()));

	TTF_SetFontKerning(font, 1);
}

GfuiFontClass::~GfuiFontClass()
{
	TTF_CloseFont(font);
}

int GfuiFontClass::getHeight() const
{
	int w, h;

	if (TTF_SizeUTF8(font, "X", &w, &h))
		return -1;

	return h / scale_factor;
}

int GfuiFontClass::getWidth(const char* text) const
{
	int w, h;

	if (TTF_SizeUTF8(font, text, &w, &h))
		return -1;

	return w / scale_factor;
}

int GfuiFontClass::drawString(int X, int Y, const char* text,
	const float *color) const
{
	Uint8 r, g, b;
	GLuint texture;

	if (!strlen(text))
		return 0;
	else if (color) {
		r = static_cast<Uint8>(255.0 * color[0]);
		g = static_cast<Uint8>(255.0 * color[1]);
		b = static_cast<Uint8>(255.0 * color[2]);
	}
	else
		r = g = b = 255;

	SDL_Color fg = {r, g, b};
	SDL_Surface *psurface = TTF_RenderUTF8_Blended(font, text, fg);

	if (!psurface) {
		GfLogError("TTF_RenderUTF8_Solid failed: %s\n", TTF_GetError());
		return -1;
	}

	Uint32 rmask, gmask, bmask, amask = 0xff000000;

	if (SDL_BYTEORDER == SDL_LIL_ENDIAN) {
		rmask = 0x00ff0000;
		gmask = 0x0000ff00;
		bmask = 0x000000ff;
	} else {
		rmask = 0x000000ff;
		gmask = 0x0000ff00;
		bmask = 0x00ff0000;
	}

	SDL_Surface *surface = SDL_CreateRGBSurface(0, psurface->w, psurface->h,
		32, rmask, gmask, bmask, amask);

	if (!surface) {
		GfLogError("SDL_CreateRGBSurface failed: %s\n", SDL_GetError());
		SDL_FreeSurface(psurface);
		return -1;
	}

  	SDL_BlitSurface(psurface, NULL, surface, NULL);

	glEnable(GL_TEXTURE_2D);
	glGenTextures(1, &texture);
	glBindTexture(GL_TEXTURE_2D, texture);
	glEnable(GL_BLEND);
	glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
	glTexParameterf(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
  	glTexParameterf(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
	glTexParameterf(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
	glTexParameterf(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
	glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA, surface->w, surface->h, 0,
		GL_BGRA, GL_UNSIGNED_BYTE, surface->pixels);

	float realw = surface->w / scale_factor,
		realh = surface->h / scale_factor;

	glBegin(GL_QUADS);
	glTexCoord2f(0, 0); glVertex2f(X, Y + realh);
	glTexCoord2f(1, 0); glVertex2f(X + realw, Y + realh);
	glTexCoord2f(1, 1); glVertex2f(X + realw, Y);
	glTexCoord2f(0, 1); glVertex2f(X, Y);
	glEnd();

	glDeleteTextures(1, &texture);
	SDL_FreeSurface(surface);
	SDL_FreeSurface(psurface);
	return 0;
}

/* Text drawn in quantity: one texture with all the characters */
static const int AtlasSize = 1024;
static const int AtlasPx = 48;
static GLuint atlas = 0;
static bool atlasFailed = false;
static struct { float u0, v0, u1, v1, w, adv; } glyphs[256];

static void gfuiReleaseAtlas()
{
	// The OpenGL context may already be gone, along with its textures.
	atlas = 0;
	atlasFailed = false;
}

static bool gfuiMakeAtlas()
{
	if (atlas || atlasFailed)
		return atlas != 0;

	char path[1024];
	snprintf(path, sizeof(path), "%sdata/fonts/LiberationSans/LiberationSans-Bold.ttf", GfDataDir());
	TTF_Font *font = TTF_OpenFont(path, AtlasPx - 8);
	SDL_Surface *page = SDL_CreateRGBSurfaceWithFormat(0, AtlasSize, AtlasSize, 32, SDL_PIXELFORMAT_RGBA32);

	atlasFailed = !font || !page;

	if (!atlasFailed)
	{
		int x = 1, y = 1;
		const SDL_Color white = { 255, 255, 255, 255 };
		const int line = TTF_FontHeight(font) + 2;

		SDL_FillRect(page, NULL, SDL_MapRGBA(page->format, 255, 255, 255, 0));
		memset(glyphs, 0, sizeof(glyphs));

		for (int c = 32; c < 256; c++)
		{
			int adv = 0;

			if ((c >= 127 && c < 160) || TTF_GlyphMetrics(font, c, NULL, NULL, NULL, NULL, &adv))
				continue;

			SDL_Surface *g = TTF_RenderGlyph_Blended(font, c, white);

			if (!g)
				continue;
			if (x + g->w + 2 > AtlasSize)
			{
				x = 1;
				y += line;
			}
			if (y + g->h <= AtlasSize)
			{
				SDL_Rect to = { x, y, g->w, g->h };

				SDL_SetSurfaceBlendMode(g, SDL_BLENDMODE_NONE);
				SDL_BlitSurface(g, NULL, page, &to);
				glyphs[c].u0 = (float)x / AtlasSize;
				glyphs[c].u1 = (float)(x + g->w) / AtlasSize;
				glyphs[c].v0 = (float)y / AtlasSize;
				glyphs[c].v1 = (float)(y + g->h) / AtlasSize;
				glyphs[c].w = (float)g->w / g->h;
				glyphs[c].adv = (float)adv / g->h;
			}
			x += g->w + 2;
			SDL_FreeSurface(g);
		}

		glGenTextures(1, &atlas);
		glBindTexture(GL_TEXTURE_2D, atlas);
		glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
		glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR_MIPMAP_LINEAR);
		glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
		glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
		glPixelStorei(GL_UNPACK_ALIGNMENT, 4);
		glTexParameteri(GL_TEXTURE_2D, 0x8191 /* GL_GENERATE_MIPMAP */, GL_TRUE);
		glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA, AtlasSize, AtlasSize, 0, GL_RGBA, GL_UNSIGNED_BYTE, page->pixels);
	}
	else
		GfLogError("Fast text: no font or no memory (%s)\n", path);

	if (font)
		TTF_CloseFont(font);
	if (page)
		SDL_FreeSurface(page);

	return atlas != 0;
}

// Next character, '?' beyond U+00FF
static int gfuiNextChar(const char *&p)
{
	int c = (unsigned char)*p++;

	if (c < 0x80)
		return c;
	if ((c & 0xE0) == 0xC0 && (*p & 0xC0) == 0x80)
	{
		c = ((c & 0x1F) << 6) | (*p++ & 0x3F);
		return c < 256 ? c : '?';
	}
	while ((*p & 0xC0) == 0x80)
		p++;

	return '?';
}

float GfuiTextWidth(const char *text, float height)
{
	float w = 0.0f;

	if (gfuiMakeAtlas())
		while (*text)
			w += glyphs[gfuiNextChar(text)].adv;

	return w * height;
}

void GfuiText(const char *text, const float *color, float x, float y, float height, int hAlign)
{
	if (!gfuiMakeAtlas())
		return;

	if ((hAlign & GFUI_ALIGN_HMASK) == GFUI_ALIGN_HR)
		x -= GfuiTextWidth(text, height);
	else if ((hAlign & GFUI_ALIGN_HMASK) == GFUI_ALIGN_HC)
		x -= GfuiTextWidth(text, height) / 2.0f;

	glEnable(GL_TEXTURE_2D);
	glBindTexture(GL_TEXTURE_2D, atlas);
	glTexEnvi(GL_TEXTURE_ENV, GL_TEXTURE_ENV_MODE, GL_MODULATE);
	glColor4fv(color);
	glBegin(GL_QUADS);
	while (*text)
	{
		const int c = gfuiNextChar(text);
		const float w = glyphs[c].w * height;

		glTexCoord2f(glyphs[c].u0, glyphs[c].v0); glVertex2f(x, y + height);
		glTexCoord2f(glyphs[c].u0, glyphs[c].v1); glVertex2f(x, y);
		glTexCoord2f(glyphs[c].u1, glyphs[c].v1); glVertex2f(x + w, y);
		glTexCoord2f(glyphs[c].u1, glyphs[c].v0); glVertex2f(x + w, y + height);
		x += glyphs[c].adv * height;
	}
	glEnd();
	glDisable(GL_TEXTURE_2D);
}

static bool requests[GFUI_REQ_NB];
static std::string notice;
static double noticeEnd = 0.0;

void GfuiRequest(int what)
{
	requests[what] = true;
}

bool GfuiRequested(int what)
{
	const bool requested = requests[what];

	requests[what] = false;

	return requested;
}

void GfuiNotice(const char *text)
{
	notice = text;
	noticeEnd = GfTimeClock() + 2.5;
}

static float topUsed = 0.0f;

void GfuiSetTopUsed(float part)
{
	topUsed = part;
}

float GfuiTopUsed()
{
	return topUsed;
}

const char *GfuiCurrentNotice()
{
	return GfTimeClock() < noticeEnd ? notice.c_str() : NULL;
}
