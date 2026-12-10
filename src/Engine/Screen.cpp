/*
 * Copyright 2010-2016 OpenXcom Developers.
 *
 * This file is part of OpenXcom.
 *
 * OpenXcom is free software: you can redistribute it and/or modify
 * it under the terms of the GNU General Public License as published by
 * the Free Software Foundation, either version 3 of the License, or
 * (at your option) any later version.
 *
 * OpenXcom is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
 * GNU General Public License for more details.
 *
 * You should have received a copy of the GNU General Public License
 * along with OpenXcom.  If not, see <http://www.gnu.org/licenses/>.
 */
#include "Screen.h"
#include <algorithm>
#include <sstream>
#include <cmath>
#include <iomanip>
#ifdef __wii__
#include <ogc/video.h>
#include <ogc/conf.h>
#include <ogc/video_types.h>
#include "../wii/WiiPlatform.h"
#else
#include <climits>
#include <cstdio>
#endif
#include "../lodepng.h"
#include "Exception.h"
#include "Surface.h"
#include "Logger.h"
#include "Action.h"
#include "Options.h"
#include "CrossPlatform.h"
#include "FileMap.h"
#include "Zoom.h"
#include "Timer.h"
#include <SDL.h>

namespace OpenXcom
{
#ifdef __wii__
static bool MatchSurface(
	const Surface* s, const int w, const int h, const int b)
{
	if (!s) return false;
	const auto surf(s->getSurface());
	if (!surf) return false;
	const auto fmt(surf->format);
	if (!fmt) return false;
	return w == surf->w && h == surf->h && b == fmt->BitsPerPixel;
}

static Surface* ChooseSurface(
	Surface* s1, Surface* s2, const int w, const int h, const int b)
{
	return
		MatchSurface(s1, w, h, b) ? s1 : MatchSurface(s2, w, h, b) ? s2 : nullptr;
}
#endif

const int Screen::ORIGINAL_WIDTH = 320;
const int Screen::ORIGINAL_HEIGHT = 200;

static const int VIDEO_WINDOW_POS_LEN = 40;
static char VIDEO_WINDOW_POS[VIDEO_WINDOW_POS_LEN];

static const char* SDL_VIDEO_CENTERED_UNSET = "SDL_VIDEO_CENTERED=";
static const char* SDL_VIDEO_CENTERED_CENTER = "SDL_VIDEO_CENTERED=center";
static const char* SDL_VIDEO_WINDOW_POS_UNSET = "SDL_VIDEO_WINDOW_POS=";

/**
 * Sets up all the internal display flags depending on
 * the current video settings.
 */
void Screen::makeVideoFlags()
{
#ifdef __wii__
	// Wii: the console is always a hardware fullscreen display;
	// window positioning, resizing and borderless modes from desktop
	// options are meaningless here.
	_flags = SDL_HWSURFACE|SDL_DOUBLEBUF|SDL_HWPALETTE|SDL_FULLSCREEN;
	_bpp = (use32bitScaler() || useOpenGL()) ? 32 : 8;
	_baseWidth = Options::baseXResolution;
	_baseHeight = Options::baseYResolution;
#else
	_flags = SDL_HWSURFACE|SDL_DOUBLEBUF|SDL_HWPALETTE;
	if (Options::asyncBlit)
	{
		_flags |= SDL_ASYNCBLIT;
	}
	if (useOpenGL())
	{
		_flags = SDL_OPENGL;
		SDL_GL_SetAttribute( SDL_GL_RED_SIZE, 5 );
		SDL_GL_SetAttribute( SDL_GL_GREEN_SIZE, 5 );
		SDL_GL_SetAttribute( SDL_GL_BLUE_SIZE, 5 );
		SDL_GL_SetAttribute( SDL_GL_DEPTH_SIZE, 16 );
		SDL_GL_SetAttribute( SDL_GL_DOUBLEBUFFER, 1 );
	}
	if (Options::allowResize)
	{
		_flags |= SDL_RESIZABLE;
	}

	// Handle window positioning
	if (!Options::fullscreen && Options::rootWindowedMode)
	{
		snprintf(VIDEO_WINDOW_POS, VIDEO_WINDOW_POS_LEN, "SDL_VIDEO_WINDOW_POS=%d,%d", Options::windowedModePositionX, Options::windowedModePositionY);
		SDL_putenv(VIDEO_WINDOW_POS);
		SDL_putenv((char *)SDL_VIDEO_CENTERED_UNSET);
	}
	else if (Options::borderless)
	{
		SDL_putenv((char *)SDL_VIDEO_WINDOW_POS_UNSET);
		SDL_putenv((char *)SDL_VIDEO_CENTERED_CENTER);
	}
	else
	{
		SDL_putenv((char *)SDL_VIDEO_WINDOW_POS_UNSET);
		SDL_putenv((char *)SDL_VIDEO_CENTERED_UNSET);
	}

	// Handle display mode
	if (Options::fullscreen)
	{
		_flags |= SDL_FULLSCREEN;
	}
	if (Options::borderless)
	{
		_flags |= SDL_NOFRAME;
	}

	_bpp = (use32bitScaler() || useOpenGL()) ? 32 : 8;
	_baseWidth = Options::baseXResolution;
	_baseHeight = Options::baseYResolution;
#endif
}


/**
 * Initializes a new display screen for the game to render contents to.
 * The screen is set up based on the current options.
 */
Screen::Screen() : _baseWidth(ORIGINAL_WIDTH), _baseHeight(ORIGINAL_HEIGHT), _scaleX(1.0), _scaleY(1.0), _flags(0), _numColors(0), _firstColor(0), _pushPalette(false), _surface(0)
#ifdef __wii__
	, _screen{}, _surface1{}, _surface2{}
#endif
{
	resetDisplay();
	memset(deferredPalette, 0, 256*sizeof(SDL_Color));
}

/**
 * Deletes the buffer from memory. The display screen itself
 * is automatically freed once SDL shuts down.
 */
Screen::~Screen()
{
#ifdef __wii__
	if (_surface1) delete _surface1;
	if (_surface2) delete _surface2;
	// don't delete _surface because it's presumably one of the above
#else
	delete _surface;
#endif
}

/**
 * Returns the screen's internal buffer surface. Any
 * contents that need to be shown will be blitted to this.
 * @return Pointer to the buffer surface.
 */
Surface *Screen::getSurface()
{
	_pushPalette = true;
	return _surface;
}

/**
 * Handles screen key shortcuts.
 * @param action Pointer to an action.
 */
void Screen::handle(Action *action)
{
	if (Options::debug)
	{
		if (action->getDetails()->type == SDL_KEYDOWN && action->getDetails()->key.keysym.sym == SDLK_F8)
		{
			switch(Timer::gameSlowSpeed)
			{
				case 1: Timer::gameSlowSpeed = 5; break;
				case 5: Timer::gameSlowSpeed = 15; break;
				default: Timer::gameSlowSpeed = 1; break;
			}
		}
	}

	if (action->getDetails()->type == SDL_KEYDOWN && action->getDetails()->key.keysym.sym == SDLK_RETURN && (SDL_GetModState() & KMOD_ALT) != 0)
	{
#ifdef __wii__
		// The display mode is fixed by the console settings;
		// ignore the fullscreen toggle.
		(void)action;
#else
		Options::fullscreen = !Options::fullscreen;
		resetDisplay();
#endif
	}
	else if (action->getDetails()->type == SDL_KEYDOWN && action->getDetails()->key.keysym.sym == Options::keyScreenshot)
	{
		std::ostringstream ss;
		int i = 0;
		do
		{
			ss.str("");
			ss << Options::getMasterUserFolder() << "screen" << std::setfill('0') << std::setw(3) << i << ".png";
			i++;
		}
		while (CrossPlatform::fileExists(ss.str()));
		screenshot(ss.str());
		return;
	}
}


/**
 * Renders the buffer's contents onto the screen, applying
 * any necessary filters or conversions in the process.
 * If the scaling factor is bigger than 1, the entire contents
 * of the buffer are resized by that factor (eg. 2 = doubled)
 * before being put on screen.
 */
void Screen::flip()
{
#ifdef __wii__
	// Wii: route upscaling through the GX GPU hardware.
	// When the content area is smaller than the display's content area
	// (exact 2x upscaling: 424x200 -> 848x400 or 320x200 -> 640x400),
	// upload the surface at its native resolution and let the hardware
	// bilinear filter (GX_TRUE) scale it up to the full 480p content quad.
	// When the sizes match (1:1, with or without letterbox bands), fall
	// back to the existing direct blit.
	const int contentW = _surface->getSurface()->w;
	const int contentH = _surface->getSurface()->h;
	const int dstW = getWidth() - _leftBlackBand - _rightBlackBand;
	const int dstH = getHeight() - _topBlackBand - _bottomBlackBand;
	if (contentW < dstW || contentH < dstH)
	{
		WiiPlatform::setHWScale(contentW, contentH);
		// Blit 1:1 at origin; only the top-left contentW x contentH region
		// is uploaded (the rest of the texture stays black).
		SDL_BlitSurface(_surface->getSurface(), 0, _screen, 0);
	}
	else
	{
		WiiPlatform::resetHWScale();
		if (_topBlackBand || _bottomBlackBand || _leftBlackBand || _rightBlackBand)
		{
			SDL_Rect dstrect = {(Sint16)_leftBlackBand, (Sint16)_topBlackBand, (Uint16)contentW, (Uint16)contentH};
			SDL_BlitSurface(_surface->getSurface(), NULL, _screen, &dstrect);
		}
		else
		{
			SDL_BlitSurface(_surface->getSurface(), 0, _screen, 0);
		}
	}
#else
	if (getWidth() != _baseWidth || getHeight() != _baseHeight || useOpenGL())
	{
		Zoom::flipWithZoom(_surface->getSurface(), _screen, _topBlackBand, _bottomBlackBand, _leftBlackBand, _rightBlackBand, &glOutput);
	}
	else
	{
		SDL_BlitSurface(_surface->getSurface(), 0, _screen, 0);
	}
#endif

	// perform any requested palette update
	if (_pushPalette && _numColors && _screen->format->BitsPerPixel == 8)
	{
		if (_screen->format->BitsPerPixel == 8 && SDL_SetColors(_screen, &(deferredPalette[_firstColor]), _firstColor, _numColors) == 0)
		{
			Log(LOG_DEBUG) << "Display palette doesn't match requested palette";
		}
		_numColors = 0;
		_pushPalette = false;
	}



	if (SDL_Flip(_screen) == -1)
	{
		throw Exception(SDL_GetError());
	}
}

/**
 * Clears all the contents out of the internal buffer.
 */
void Screen::clear()
{
	_surface->clear();
	if (_screen->flags & SDL_SWSURFACE) memset(_screen->pixels, 0, _screen->h*_screen->pitch);
	else SDL_FillRect(_screen, &_clear, 0);
}

/**
 * Changes the 8bpp palette used to render the screen's contents.
 * @param colors Pointer to the set of colors.
 * @param firstcolor Offset of the first color to replace.
 * @param ncolors Amount of colors to replace.
 * @param immediately Apply palette changes immediately, otherwise wait for next blit.
 */
void Screen::setPalette(SDL_Color* colors, int firstcolor, int ncolors, bool immediately)
{
	if (_numColors && (_numColors != ncolors) && (_firstColor != firstcolor))
	{
		// an initial palette setup has not been committed to the screen yet
		// just update it with whatever colors are being sent now
		memmove(&(deferredPalette[firstcolor]), colors, sizeof(SDL_Color)*ncolors);
		_numColors = 256; // all the use cases are just a full palette with 16-color follow-ups
		_firstColor = 0;
	} else
	{
		memmove(&(deferredPalette[firstcolor]), colors, sizeof(SDL_Color) * ncolors);
		_numColors = ncolors;
		_firstColor = firstcolor;
	}

	_surface->setPalette(colors, firstcolor, ncolors);

	// defer actual update of screen until SDL_Flip()
	if (immediately && _screen->format->BitsPerPixel == 8 && SDL_SetColors(_screen, colors, firstcolor, ncolors) == 0)
	{
		Log(LOG_DEBUG) << "Display palette doesn't match requested palette";
	}

	// Sanity check
	/*
	SDL_Color *newcolors = _screen->format->palette->colors;
	for (int i = firstcolor, j = 0; i < firstcolor + ncolors; i++, j++)
	{
		Log(LOG_DEBUG) << (int)newcolors[i].r << " - " << (int)newcolors[i].g << " - " << (int)newcolors[i].b;
		Log(LOG_DEBUG) << (int)colors[j].r << " + " << (int)colors[j].g << " + " << (int)colors[j].b;
		if (newcolors[i].r != colors[j].r ||
			newcolors[i].g != colors[j].g ||
			newcolors[i].b != colors[j].b)
		{
			Log(LOG_ERROR) << "Display palette doesn't match requested palette";
			break;
		}
	}
	*/
}

/**
 * Returns the screen's 8bpp palette.
 * @return Pointer to the palette's colors.
 */
SDL_Color *Screen::getPalette() const
{
	return (SDL_Color*)deferredPalette;
}

/**
 * Returns the width of the screen.
 * @return Width in pixels.
 */
int Screen::getWidth() const
{
	return _screen->w;
}

/**
 * Returns the height of the screen.
 * @return Height in pixels
 */
int Screen::getHeight() const
{
	return _screen->h;
}

/**
 * Resets the screen surfaces based on the current display options,
 * as they don't automatically take effect.
 * @param resetVideo Reset display surface.
 */
void Screen::resetDisplay(bool resetVideo)
{
	int width = Options::displayWidth;
	int height = Options::displayHeight;
#ifdef __wii__
	// Wii: the video mode is dictated by the console settings
	// (scan mode + aspect ratio), not by the saved game options.
	if (VIDEO_GetVideoScanMode() == VI_INTERLACE)
	{
		// 480i: force a low-res 4:3 canvas (crisp look, no interlaced text shimmer)
		width = 320;
		height = 240;
	}
	else if (CONF_GetAspectRatio() == CONF_ASPECT_4_3)
	{
		// 480p 4:3: standard definition sharp resolution
		width = 640;
		height = 480;
	}
	else
	{
		// 480p 16:9: full anamorphic wide canvas (2/3 scale of 720p);
		// devkitpro's SDL registers this exact 848x480 mode on the Wii
		width = 848;
		height = 480;
	}
	Log(LOG_INFO) << "Wii  video mode: " << width << "x" << height;
	Log(LOG_INFO) << "Geo  resolution BEFORE: " << Options::baseXGeoscape    << "x" << Options::baseYGeoscape    << ", scale=" << Options::geoscapeScale;
	Log(LOG_INFO) << "Batt resolution BEFORE: " << Options::baseXBattlescape << "x" << Options::baseYBattlescape << ", scale=" << Options::battlescapeScale;
	// Set geoscape/battlescape resolutions based on scale options.
	// Scale 0 ("Original"): pixel-doubled, same as UI base resolution.
	// Scale > 0 ("Full Display"): full display content area.
	if (width == 848)
	{
		Options::baseXGeoscape    = (Options::geoscapeScale > 0) ? 848 : 424;
		Options::baseYGeoscape    = (Options::geoscapeScale > 0) ? 400 : 200;
		Options::baseXBattlescape = (Options::battlescapeScale > 0) ? 848 : 424;
		Options::baseYBattlescape = (Options::battlescapeScale > 0) ? 400 : 200;
	}
	else if (width == 640)
	{
		Options::baseXGeoscape    = (Options::geoscapeScale > 0) ? 640 : 320;
		Options::baseYGeoscape    = (Options::geoscapeScale > 0) ? 400 : 200;
		Options::baseXBattlescape = (Options::battlescapeScale > 0) ? 640 : 320;
		Options::baseYBattlescape = (Options::battlescapeScale > 0) ? 400 : 200;
	}
	else
	{
		// 320×240: all resolutions are 320×200
		Options::baseXGeoscape    = 320;
		Options::baseYGeoscape    = 200;
		Options::baseXBattlescape = 320;
		Options::baseYBattlescape = 200;
	}
	Log(LOG_INFO) << "Geo  resolution AFTER:  " << Options::baseXGeoscape    << "x" << Options::baseYGeoscape    << ", scale=" << Options::geoscapeScale;
	Log(LOG_INFO) << "Batt resolution AFTER:  " << Options::baseXBattlescape << "x" << Options::baseYBattlescape << ", scale=" << Options::battlescapeScale;
	Log(LOG_INFO) << "Base resolution BEFORE: " << Options::baseXResolution  << "x" << Options::baseYResolution;
	// Set the UI context resolution (baseXResolution/baseYResolution).
	//
	// Geoscape/battlescape states set baseXResolution to baseXGeoscape or
	//  baseXBattlescape before calling resetDisplay(). When these differ from the
	//  UI resolution, it means they're running with non-original scaling, and we
	//  must preserve it; otherwise, we set the standard UI resolution.
	{
		const int uiW{(width == 848) ? 424 : 320};
		constexpr int uiH{200};
		const bool inFDGeoscape{
			(Options::baseXResolution == Options::baseXGeoscape &&
			 Options::baseYResolution == Options::baseYGeoscape) &&
			(Options::baseXGeoscape != uiW || Options::baseYGeoscape != uiH)};
		const bool inFDBattlescape {
			(Options::baseXResolution == Options::baseXBattlescape &&
			 Options::baseYResolution == Options::baseYBattlescape) &&
			(Options::baseXBattlescape != uiW || Options::baseYBattlescape != uiH)};
		if (!inFDGeoscape && !inFDBattlescape)
		{
			Options::baseXResolution = uiW;
			Options::baseYResolution = uiH;
		}
	}
	Log(LOG_INFO) << "Base resolution AFTER:  " << Options::baseXResolution  << "x" << Options::baseYResolution;
	// Keep the options in sync with the console settings
	Options::displayWidth = width;
	Options::displayHeight = height;
	Options::fullscreen = true;
	// Aspect ratio / pillarboxing is handled automatically by the console
	Options::keepAspectRatio = true;
#endif
#ifdef __linux__
	Uint32 oldFlags = _flags;
#endif
	makeVideoFlags();

	if (!_surface || (_surface->getSurface()->format->BitsPerPixel != _bpp ||
		_surface->getSurface()->w != _baseWidth ||
		_surface->getSurface()->h != _baseHeight)) // don't reallocate _surface if not necessary, it's a waste of CPU cycles
	{
#ifdef __wii__
		// Wii design is to lazily allocate surfaces, and track up to 2 of them:
		// - large buffer for everything in 480i, or for full display battlescape
		//    and/or geoscape in 480p
		// - small buffer for default battlescape and/or geoscape and/or everything
		//    else in 480p

		// reuse existing matching surface if one exists
		//
		// if we already have a matching surface, reuse it
		const int curBpp{Screen::use32bitScaler() ? 32 : 8};
		_surface = ChooseSurface(
			_surface1, _surface2, _baseWidth, _baseHeight, curBpp);
		if (_surface)
		{
			Log(LOG_INFO) << "Reusing existing _surface" << (_surface == _surface1 ? '1' : '2') << '@' << (void*)_surface << ": " << _surface->getSurface()->w << 'x' << _surface->getSurface()->h << '@' << curBpp;
		}
		else
		{
			// no match; allocate new surface
			Log(LOG_INFO) << "Allocating surface: " << _baseWidth << 'x' << _baseHeight << '@' << curBpp;
			_surface = new Surface(_baseWidth, _baseHeight, 0, 0, curBpp);

			// record in first available reuse slot, rotating out oldest if needed
			if (_surface1)
			{
				if (_surface2)
				{
					Log(LOG_WARNING) << "Rotating out old surface";
					delete _surface1;
					_surface1 = _surface2;
				}
				_surface2 = _surface;
			}
			else
			{
				_surface1 = _surface;
			}
		}
#else
		if (_surface) delete _surface;
		_surface = new Surface(_baseWidth, _baseHeight, 0, 0, Screen::use32bitScaler() ? 32 : 8); // only HQX/XBRZ needs 32bpp for this surface; the OpenGL class has its own 32bpp buffer
#endif
		if (_surface->getSurface()->format->BitsPerPixel == 8) _surface->setPalette(deferredPalette);
	}
	SDL_SetColorKey(_surface->getSurface(), 0, 0); // turn off color key!

#ifdef __wii__
	if (_screen && _screen->format)
		Log(LOG_INFO) << "resetVideo=" << resetVideo << ", _screen->format->BitsPerPixel=" << (unsigned short)_screen->format->BitsPerPixel << ", _bpp=" << _bpp;
	else
		Log(LOG_INFO) << "resetVideo=" << resetVideo << ", _screen=NULL, _bpp=" << _bpp;
	if (_screen) resetVideo = false;
#endif
	if (resetVideo || _screen->format->BitsPerPixel != _bpp)
	{
#ifdef __linux__
		// Workaround for segfault when switching to opengl
		if (!(oldFlags & SDL_OPENGL) && (_flags & SDL_OPENGL))
		{
			Uint8 cursor = 0;
			char *_oldtitle = 0;
			SDL_WM_GetCaption(&_oldtitle, NULL);
			std::string title(_oldtitle);
			SDL_QuitSubSystem(SDL_INIT_VIDEO);
			SDL_InitSubSystem(SDL_INIT_VIDEO);
			SDL_ShowCursor(SDL_ENABLE);
			SDL_EnableUNICODE(1);
			SDL_WM_SetCaption(title.c_str(), 0);
			SDL_SetCursor(SDL_CreateCursor(&cursor, &cursor, 1,1,0,0));
		}
#endif
		Log(LOG_INFO) << "Attempting to set display to " << width << "x" << height << "x" << _bpp << "...";
		_screen = SDL_SetVideoMode(width, height, _bpp, _flags);
		if (_screen == 0)
		{
			Log(LOG_ERROR) << SDL_GetError();
			Log(LOG_INFO) << "Attempting to set display to default resolution...";
			_screen = SDL_SetVideoMode(640, 400, _bpp, _flags);
			if (_screen == 0)
			{
				if (_flags & SDL_OPENGL)
				{
					Options::useOpenGL = false;
				}
				throw Exception(SDL_GetError());
			}
		}
		Log(LOG_INFO) << "Display set to " << getWidth() << "x" << getHeight() << "x" << (int)_screen->format->BitsPerPixel << ".";
	}
	else
	{
		clear();
	}

#ifdef __wii__
	Log(LOG_INFO) << "BEFORE CALC: Options: "
		<< "displayWidth=" << Options::displayWidth << ", Options::displayHeight=" << Options::displayHeight
		<< ", _scaleX=" << _scaleX << ", _scaleY" << _scaleY
		<< ", _clear.x=" << _clear.x << ", _clear.y=" << _clear.y
		<< ", _clear.w=" << _clear.w << ", _clear.h=" << _clear.h
		<< ", _topBlackBand=" << _topBlackBand << ", _bottomBlackBand=" << _bottomBlackBand
		<< ", _leftBlackBand=" << _leftBlackBand << ", _rightBlackBand=" << _rightBlackBand
		<< ", _cursorTopBlackBand" << _cursorTopBlackBand << ", _cursorLeftBlackBand=" << _cursorLeftBlackBand
		;
#endif
	Options::displayWidth = getWidth();
	Options::displayHeight = getHeight();
	_scaleX = getWidth() / (double)_baseWidth;
	_scaleY = getHeight() / (double)_baseHeight;
	_clear.x = 0;
	_clear.y = 0;
	_clear.w = getWidth();
	_clear.h = getHeight();

	double pixelRatioY = 1.0;
	if (Options::nonSquarePixelRatio && !Options::allowResize)
	{
		pixelRatioY = 1.2;
	}
	bool cursorInBlackBands;
	if (!Options::keepAspectRatio)
	{
		cursorInBlackBands = false;
	}
	else if (Options::fullscreen)
	{
		cursorInBlackBands = Options::cursorInBlackBandsInFullscreen;
	}
	else if (!Options::borderless)
	{
		cursorInBlackBands = Options::cursorInBlackBandsInWindow;
	}
	else
	{
		cursorInBlackBands = Options::cursorInBlackBandsInBorderlessWindow;
	}

	if (_scaleX > _scaleY && Options::keepAspectRatio)
	{
		int targetWidth = (int)floor(_scaleY * (double)_baseWidth);
		_topBlackBand = _bottomBlackBand = 0;
		_leftBlackBand = (getWidth() - targetWidth) / 2;
		if (_leftBlackBand < 0)
		{
			_leftBlackBand = 0;
		}
		_rightBlackBand = getWidth() - targetWidth - _leftBlackBand;
		_cursorTopBlackBand = 0;

		if (cursorInBlackBands)
		{
			_scaleX = _scaleY;
			_cursorLeftBlackBand = _leftBlackBand;
		}
		else
		{
			_cursorLeftBlackBand = 0;
		}
	}
	else if (_scaleY > _scaleX && Options::keepAspectRatio)
	{
		int targetHeight = (int)floor(_scaleX * (double)_baseHeight * pixelRatioY);
		_topBlackBand = (getHeight() - targetHeight) / 2;
		if (_topBlackBand < 0)
		{
			_topBlackBand = 0;
		}
		_bottomBlackBand = getHeight() - targetHeight - _topBlackBand;
		if (_bottomBlackBand < 0)
		{
			_bottomBlackBand = 0;
		}
		_leftBlackBand = _rightBlackBand = 0;
		_cursorLeftBlackBand = 0;

		if (cursorInBlackBands)
		{
			_scaleY = _scaleX;
			_cursorTopBlackBand = _topBlackBand;
		}
		else
		{
			_cursorTopBlackBand = 0;
		}
	}
	else
	{
		_topBlackBand = _bottomBlackBand = _leftBlackBand = _rightBlackBand = _cursorTopBlackBand = _cursorLeftBlackBand = 0;
	}
#ifdef __wii__
	Log(LOG_INFO) << "AFTER CALC:  Options: "
		<< "displayWidth=" << Options::displayWidth << ", Options::displayHeight=" << Options::displayHeight
		<< ", _scaleX=" << _scaleX << ", _scaleY" << _scaleY
		<< ", _clear.x=" << _clear.x << ", _clear.y=" << _clear.y
		<< ", _clear.w=" << _clear.w << ", _clear.h=" << _clear.h
		<< ", _topBlackBand=" << _topBlackBand << ", _bottomBlackBand=" << _bottomBlackBand
		<< ", _leftBlackBand=" << _leftBlackBand << ", _rightBlackBand=" << _rightBlackBand
		<< ", _cursorTopBlackBand=" << _cursorTopBlackBand << ", _cursorLeftBlackBand=" << _cursorLeftBlackBand
		;
#endif

	if (useOpenGL())
	{
#ifndef __NO_OPENGL
		OpenGL::checkErrors = Options::checkOpenGLErrors;
		glOutput.init(_baseWidth, _baseHeight);
		glOutput.linear = Options::useOpenGLSmoothing; // setting from shader file will override this, though
		if (!FileMap::isResourcesEmpty())
		{
			if (!glOutput.set_shader(FileMap::getFilePath(Options::useOpenGLShader).c_str()))
			{
				Options::useOpenGLShader = "";
			}
		}
		glOutput.setVSync(Options::vSyncForOpenGL);
#endif
	}

#ifdef __wii__
	Log(LOG_INFO) << "BEFORE setPalette()";
#endif

	if (_screen->format->BitsPerPixel == 8)
	{
		setPalette(getPalette());
	}

#ifdef __wii__
	Log(LOG_INFO) << "END resetDisplay()";
#endif
}

/**
 * Returns the screen's X scale.
 * @return Scale factor.
 */
double Screen::getXScale() const
{
	return _scaleX;
}

/**
 * Returns the screen's Y scale.
 * @return Scale factor.
 */
double Screen::getYScale() const
{
	return _scaleY;
}

/**
 * Returns the screen's top black forbidden to cursor band's height.
 * @return Height in pixel.
 */
int Screen::getCursorTopBlackBand() const
{
	return _cursorTopBlackBand;
}

/**
 * Returns the screen's left black forbidden to cursor band's width.
 * @return Width in pixel.
 */
int Screen::getCursorLeftBlackBand() const
{
	return _cursorLeftBlackBand;
}

/**
 * Saves a screenshot of the screen's contents.
 * @param filename Filename of the PNG file.
 */
void Screen::screenshot(const std::string &filename) const
{
	SDL_Surface *screenshot = SDL_AllocSurface(0, getWidth() - getWidth()%4, getHeight(), 24, 0xff, 0xff00, 0xff0000, 0);

	if (useOpenGL())
	{
#ifndef __NO_OPENGL
		GLenum format = GL_RGB;

		for (int y = 0; y < getHeight(); ++y)
		{
			glReadPixels(0, getHeight()-(y+1), getWidth() - getWidth()%4, 1, format, GL_UNSIGNED_BYTE, ((Uint8*)screenshot->pixels) + y*screenshot->pitch);
		}
		glErrorCheck();
#endif
	}
	else
	{
		SDL_BlitSurface(_screen, 0, screenshot, 0);
	}

	unsigned error = lodepng::encode(filename, (const unsigned char *)(screenshot->pixels), getWidth() - getWidth()%4, getHeight(), LCT_RGB);
	if (error)
	{
		Log(LOG_ERROR) << "Saving to PNG failed: " << lodepng_error_text(error);
	}

	SDL_FreeSurface(screenshot);
}


/**
 * Check whether a 32bpp scaler has been selected.
 * @return if it is enabled with a compatible resolution.
 */
bool Screen::use32bitScaler()
{
	int w = Options::displayWidth;
	int h = Options::displayHeight;
	int baseW = Options::baseXResolution;
	int baseH = Options::baseYResolution;
	int maxScale = 0;

	if (Options::useHQXFilter)
	{
		maxScale = 4;
	}
	else if (Options::useXBRZFilter)
	{
		maxScale = 6;
	}

	for (int i = 2; i <= maxScale; i++)
	{
		if (w == baseW * i && h == baseH * i)
		{
			return true;
		}
	}
	return false;
}

/**
 * Check if OpenGL is enabled.
 * @return if it is enabled.
 */
bool Screen::useOpenGL()
{
#ifdef __NO_OPENGL
	return false;
#else
	return Options::useOpenGL;
#endif
}

/**
 * Gets the Horizontal offset from the mid-point of the screen, in pixels.
 * @return the horizontal offset.
 */
int Screen::getDX() const
{
	return (_baseWidth - ORIGINAL_WIDTH) / 2;
}

/**
 * Gets the Vertical offset from the mid-point of the screen, in pixels.
 * @return the vertical offset.
 */
int Screen::getDY() const
{
	return (_baseHeight - ORIGINAL_HEIGHT) / 2;
}

/**
 * Changes a given scale, and if necessary, switch the current base resolution.
 * @param type the new scale level.
 * @param width reference to which x scale to adjust.
 * @param height reference to which y scale to adjust.
 * @param change should we change the current scale.
 */
void Screen::updateScale(int type, int &width, int &height, bool change)
{
	double pixelRatioY = 1.0;

	if (Options::nonSquarePixelRatio)
	{
		pixelRatioY = 1.2;
	}
#ifdef __wii__
	Log(LOG_INFO) << "::updateScale(): BEFORE: type=" << type << ", width=" << width << ", height=" << height << ", change=" << change << ", Options::baseXResolution=" << Options::baseXResolution << ", Options::baseYResolution=" << Options::baseYResolution << ", pixelRatioY=" << pixelRatioY;
#endif

	switch (type)
	{
#ifdef __wii__
	case SCALE_SCREEN:
		// Full-display content: the 4:3 content area within the 16:9 display.
		// 848x400 for 16:9 (480p), 640x400 for 4:3 (480p), 320x200 for interlaced (480i).
		width = Options::displayWidth;
		height = (Options::displayHeight * 5) / 6;
		break;
#else
	case SCALE_15X:
		width = Screen::ORIGINAL_WIDTH * 1.5;
		height = Screen::ORIGINAL_HEIGHT * 1.5;
		break;
	case SCALE_2X:
		width = Screen::ORIGINAL_WIDTH * 2;
		height = Screen::ORIGINAL_HEIGHT * 2;
		break;
	case SCALE_SCREEN_DIV_3:
		width = Options::displayWidth / 3.0;
		height = Options::displayHeight / pixelRatioY / 3.0;
		break;
	case SCALE_SCREEN_DIV_2:
		width = Options::displayWidth / 2.0;
		height = Options::displayHeight / pixelRatioY  / 2.0;
		break;
	case SCALE_SCREEN:
		width = Options::displayWidth;
		height = Options::displayHeight / pixelRatioY;
		break;
#endif
	case SCALE_ORIGINAL:
	default:
		width = Screen::ORIGINAL_WIDTH;
		height = Screen::ORIGINAL_HEIGHT;
		break;
	}

	// don't go under minimum resolution... it's bad, mmkay?
	width = std::max(width, Screen::ORIGINAL_WIDTH);
	height = std::max(height, Screen::ORIGINAL_HEIGHT);

	if (change && (Options::baseXResolution != width || Options::baseYResolution != height))
	{
		Options::baseXResolution = width;
		Options::baseYResolution = height;
	}
#ifdef __wii__
	Log(LOG_INFO) << "::updateScale(): AFTER: type=" << type << ", width=" << width << ", height=" << height << ", change=" << change << ", Options::baseXResolution=" << Options::baseXResolution << ", Options::baseYResolution=" << Options::baseYResolution;
#endif
}

}
