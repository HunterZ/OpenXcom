/*
 * OnScreenKeyboard - Wii-only on-screen keyboard overlay.
 *
 * Appears when a TextEdit is focused. Renders a QWERTY keyboard near the
 * focused input field, visually integrated with the game by reusing the
 * menu button font (FONT_SMALL) and the State's UI palette colours.
 *
 * Memory strategy: the cached background Surface and the 37 per-key
 * label Text objects are allocated once and held in static storage for
 * the application's lifetime. Opening/closing the keyboard repeatedly
 * therefore does not fragment the heap.
 *
 * Colour strategy: all surfaces hold 8bpp pixel indices and carry the
 * active State's palette (applied at State::init). SDL_BlitSurface
 * does colour matching using the source surface's own palette, so each
 * surface must carry the State's palette for its indices to resolve
 * correctly on the screen. Color indices are derived from the focused
 * TextEdit's colour, so the keyboard matches the active UI theme
 * (geoscape green, basescape blue, graphs, etc.):
 *   panel/border  = base+4  (dark shade)
 *   key face      = base+2  (mid shade)
 *   pressed face  = base+1  (light shade)
 *   label text    = base    (same as UI text)
 */
#ifdef __wii__

#include "OnScreenKeyboard.h"
#include "../Interface/TextEdit.h"
#include "../Interface/TextButton.h"
#include "../Mod/Mod.h"
#include <SDL_mixer.h>

namespace OpenXcom
{
// ---- Static layout data: explicit per-page key arrays (30 slots each) ----
// Last 4 slots of the letter pages are 0 (empty — no character drawn)
const UCode OnScreenKeyboard::s_lowerLayout[CONTENT_KEYS] {
	'q', 'w', 'e', 'r', 't', 'y', 'u', 'i', 'o', 'p',
	'a', 's', 'd', 'f', 'g', 'h', 'j', 'k', 'l', '\'',
	'z', 'x', 'c', 'v', 'b', 'n', 'm', ',', '-', '.'
};
const UCode OnScreenKeyboard::s_upperLayout[CONTENT_KEYS] {
	'Q', 'W', 'E', 'R', 'T', 'Y', 'U', 'I', 'O', 'P',
	'A', 'S', 'D', 'F', 'G', 'H', 'J', 'K', 'L', '\'',
	'Z', 'X', 'C', 'V', 'B', 'N', 'M', ',', '-', '.'
};
const UCode OnScreenKeyboard::s_symbolLayout[CONTENT_KEYS] {
	'1', '2', '3', '4', '5', '6', '7', '8', '9', '0',
	'!', '@', '#', '$', '%', '^', '&', '*', '(', ')',
	'"', '+', '/', ':', ';', '<', '=', '>', '?', '_'
};

// ---- Cached static members ----

Surface *OnScreenKeyboard::s_background{nullptr};
Text *OnScreenKeyboard::s_keyLabels[TOTAL_KEYS]{nullptr};
Sound *OnScreenKeyboard::s_keySound{nullptr};
bool OnScreenKeyboard::s_initialized{false};

/**
 * Creates the keyboard overlay.
 */
OnScreenKeyboard::OnScreenKeyboard() = default;

/**
 * Cleans up the keyboard (static caches are app-lifetime; not freed here).
 */
OnScreenKeyboard::~OnScreenKeyboard()
{
	_modal = nullptr;
	_visible = false;
	_heldKey = -1;
}

/**
 * One-time setup; caches the background Surface, per-key label Text objects
 * and loads the click sound. Called once after the mod is loaded.
 */
void OnScreenKeyboard::reset()
{
	// Free the cached background Surface (keyboard owns this allocation)
	delete s_background;
	s_background = nullptr;

	// Free the cached label Text objects (keyboard owns these allocations)
	for (int i{0}; i < TOTAL_KEYS; ++i)
	{
		delete s_keyLabels[i];
		s_keyLabels[i] = nullptr;
	}

	// Clear the shared sound reference. We do NOT delete the Sound object
	// because it is owned by Mod (freed in Mod::~Mod via SoundSet).
	s_keySound = nullptr;

	s_initialized = false;
}

void OnScreenKeyboard::init(Game *game)
{
	if (!game) return;
	auto mod(game->getMod());
	if (!mod) return;
	_game = game;
	_font = mod->getFont("FONT_SMALL");

	// On a restart (mods/language reloaded), the static caches hold
	// dangling pointers to the old Mod's fonts, Language, and the
	// old Mix_Chunk (freed by Mix_CloseAudio in StartState::init).
	// Free them and re-initialize with the new mod's resources.
	if (s_initialized) reset();

	buildCachedGraphics();
	s_initialized = true;
}

/**
 * Builds the cached background Surface and per-key label Text objects
 * (done only once, for the application's lifetime).
 *
 * The surfaces are created with a default palette (all black). When the
 * keyboard is shown (setModal), the State's palette is applied and the
 * background is redrawn with the correct color indices. This way the
 * keyboard always matches the active UI theme.
 */
void OnScreenKeyboard::buildCachedGraphics()
{
	// --- Cached background surface (8bpp, default palette = all black) ---
	if (!s_background) s_background = new Surface{KB_WIDTH, KB_HEIGHT, 0, 0, 8};

	// --- Per-key label Text objects ---
	// Created once; palette is applied per-show.
	auto *lang(_game->getLanguage());
	for (int i{0}; i < TOTAL_KEYS; ++i)
	{
		auto& keyLabelPtr(s_keyLabels[i]);
		if (keyLabelPtr) continue;
		keyLabelPtr = new Text{KEY_W, KEY_H, 0, 0};
		auto& keyLabel(*keyLabelPtr);
		keyLabel.setSmall();
		keyLabel.setAlign(ALIGN_CENTER);
		keyLabel.setVerticalAlign(ALIGN_MIDDLE);
		keyLabel.initText(_font, _font, lang);
	}

	// --- Click sound: reuse the menu button press sound ---
	if (!s_keySound) s_keySound = TextButton::soundPress;
}

/**
 * Refreshes all cached label Text objects to match the current page.
 * Called when the page changes.
 */
void OnScreenKeyboard::refreshLabels()
{
	for (int i{0}; i < TOTAL_KEYS; ++i)
	{
		std::string label;
		if (i < CONTENT_KEYS)
		{
			const auto c((char)keyChar(i));
			if (c) label = c;
		}
		else
		{
			// Function keys (7 total)
			switch (i - CONTENT_KEYS)
			{
				case 0: label = "abc";   break;   // lowercase page
				case 1: label = "ABC";   break;   // uppercase page
				case 2: label = "123";   break;   // symbols/digits page
				case 3: label = "SPACE"; break;
				case 4: label = "DEL";   break;
				case 5: label = "CLR";   break;
				case 6: label = "OK";    break;
			}
		}
		s_keyLabels[i]->setText(label);
	}
}

/**
 * Shows the keyboard for the given focused TextEdit, positioned near it.
 * Pass 0 to hide the keyboard.
 */
void OnScreenKeyboard::setModal(TextEdit *edit)
{
	if (edit == _modal)
	{
		if (_visible) reposition(edit->getX(), edit->getY());
		return;
	}
	_modal = edit;
	_visible = _modal;

	if (!_visible)
	{
		_heldKey = -1;
		return;
	}

	reposition(edit->getX(), edit->getY());
	refreshLabels();
}

/**
 * Polls the active state for a focused TextEdit and shows/hides the
 * keyboard accordingly. Called every frame from Game::run().
 */
void OnScreenKeyboard::update(State *state)
{
	if (!state) return;
	auto *focused(state->getFocusedTextEdit());
	setModal(focused);
	// Recompute colors when the keyboard is visible and the
	// color base has changed (new TextEdit or state switch).
	if (!_visible) return;
	const auto base((int)_modal->getColor());
	if (base == _colorBase) return;
	_colorBase = base;
	computeColors(state);
	redrawBackground();
}

/**
 * Computes keyboard color indices from the active State's palette.
 * Uses the focused TextEdit's color to derive the keyboard's colors,
 * so it visually matches the screen theme.
 *
 * All surfaces hold 8bpp pixel indices that are blitted straight onto
 * the screen and interpreted by the active State's palette (the screen
 * palette is set to the State's palette at State::init). No per-surface
 * palette remap is required: we simply pick indices from the same 16-
 * colour block as the TextEdit's colour.
 *
 *   base+4 = dark shade   (panel fill, border)
 *   base+2 = mid shade    (key face)
 *   base+1 = light shade  (pressed key face)
 *   base   = UI colour    (label text, glyphs render base+1..base+5,
 *                           identical to the TextEdit's own text)
 */
void OnScreenKeyboard::computeColors(State *state)
{
	if (!state || !_modal) return;

	const auto base(_modal->getColor());

	// Apply the State's palette to every cached surface.
	// SDL_BlitSurface does colour matching using the source surface's
	// own palette, so the surfaces must hold the State's palette
	// for their pixel indices to resolve correctly on the screen.
	const auto statePalette(state->getPalette());
	s_background->setPalette(statePalette);
	for (int i{0}; i < TOTAL_KEYS; ++i)
		s_keyLabels[i]->setPalette(statePalette);

	_panelColor        = base + 4;
	_keyFaceColor      = base + 2;
	_keyBorderColor    = base + 4;
	_keyPressedColor   = base + 1;
	_labelColor        = base;
	_labelPressedColor = base + 1;
}

/**
 * Redraws the cached background Surface with the current color indices.
 * Called only when the color base changes.
 */
void OnScreenKeyboard::redrawBackground()
{
	s_background->clear(_panelColor);
	// Outer border
	s_background->drawRect(0,            0,             KB_WIDTH, 1,         _keyBorderColor);
	s_background->drawRect(0,            KB_HEIGHT - 1, KB_WIDTH, 1,         _keyBorderColor);
	s_background->drawRect(0,            0,             1,        KB_HEIGHT, _keyBorderColor);
	s_background->drawRect(KB_WIDTH - 1, 0,             1,        KB_HEIGHT, _keyBorderColor);

	// Key rectangles
	for (int i{0}; i < TOTAL_KEYS; ++i)
	{
		const auto x{keyX(i)};
		const auto y{keyY(i)};
		s_background->drawRect(x,     y,     KEY_W,     KEY_H,     _keyBorderColor);
		s_background->drawRect(x + 1, y + 1, KEY_W - 2, KEY_H - 2, _keyFaceColor);
	}
}

/**
 * Positions the keyboard relative to the given input field.
 * Puts it below the field if there is room, otherwise above it.
 */
void OnScreenKeyboard::reposition(int mx, int my)
{
	_kbX = 0;
	const auto y(my + 16);
	_kbY =
		y + KB_HEIGHT <= Screen::ORIGINAL_HEIGHT ?
			y :
		my > KB_HEIGHT ?
			my - KB_HEIGHT :
			0;
}

/**
 * Returns the X position of a key within the keyboard.
 */
int OnScreenKeyboard::keyX(int idx) const
{
	if (idx < 0) return 0;

	if (idx >= CONTENT_KEYS)
	{
		const auto f(idx - CONTENT_KEYS);
		return FUNC_OFFSET + f * (KEY_W + GAP);
	}

	const auto col(idx % CONTENT_COLS);
	return PADDING + col * (KEY_W + GAP);
}

/**
 * Returns the Y position of a key within the keyboard.
 */
int OnScreenKeyboard::keyY(int idx) const
{
	if (idx < 0) return 0;

	if (idx >= CONTENT_KEYS) return PADDING + CONTENT_ROWS * (KEY_H + GAP);

	const auto row(idx / CONTENT_COLS);
	return PADDING + row * (KEY_H + GAP);
}

/**
 * Returns the character for a content key on the current page.
 * Uses the explicit layout arrays so unused slots return 0.
 */
UCode OnScreenKeyboard::keyChar(int idx) const
{
	if (idx < 0 || idx >= CONTENT_KEYS) return 0;

	switch (_page)
	{
		case 0:  return s_lowerLayout [idx];
		case 1:  return s_upperLayout [idx];
		case 2:  return s_symbolLayout[idx];
		default: return 0;
	}
}

std::pair<int, int> OnScreenKeyboard::toBaseCoords(
	const int mx, const int my) const
{
	auto *screen(_game ? _game->getScreen() : nullptr);
	if (!screen) return {mx, my};
	const auto scaleX(screen->getXScale());
	const auto scaleY(screen->getYScale());
	if (scaleX <= 0.0 || scaleY <= 0.0) return {mx, my};
	const int outX((mx - screen->getCursorLeftBlackBand()) / scaleX);
	const int outY((my - screen->getCursorTopBlackBand())  / scaleY);
	return {outX, outY};
}

/**
 * Determines which key index the mouse position hits, or -1 if none.
 */
int OnScreenKeyboard::hitTest(int mx, int my) const
{
	const auto dx(mx - _kbX);
	const auto dy(my - _kbY);

	if (dx < 0 || dy < 0 || dx >= KB_WIDTH || dy >= KB_HEIGHT) return -1;

	for (int i{0}; i < TOTAL_KEYS; ++i)
	{
		const auto kx(keyX(i));
		const auto ky(keyY(i));
		if (dx >= kx && dx < kx + KEY_W && dy >= ky && dy < ky + KEY_H) return i;
	}

	return -1;
}

/**
 * Activates a key (highlight, play sound, inject event).
 */
void OnScreenKeyboard::activate(int idx)
{
	if (idx < 0 || idx >= TOTAL_KEYS) return;

	if (s_keySound) s_keySound->play(Mix_GroupAvailable(0));

	_heldKey = idx;

	switch (idx)
	{
		// abc -> lowercase page
		case CONTENT_KEYS:     _page = 0; refreshLabels(); break;
		// ABC -> uppercase page
		case CONTENT_KEYS + 1: _page = 1; refreshLabels(); break;
		// 123 -> symbols/digits page
		case CONTENT_KEYS + 2: _page = 2; refreshLabels(); break;
		// SPACE
		case CONTENT_KEYS + 3: if (_modal) { injectKey(SDLK_SPACE, ' ');   } break;
		// DEL (backspace)
		case CONTENT_KEYS + 4: if (_modal) { injectKey(SDLK_BACKSPACE, 0); } break;
		// CLEAR
		case CONTENT_KEYS + 5: if (_modal) { _modal->setText({});          } break;
		// OK / Enter
		case CONTENT_KEYS + 6: if (_modal) { injectKey(SDLK_RETURN, 0);    } break;
		// regular keys
		default:
		{
			if (idx >= CONTENT_KEYS || !_modal) break;
			const auto c(keyChar(idx));
			if (c) injectKey(SDLK_UNKNOWN, c);
		}
	}
}

/**
 * Injects a synthetic SDL key event into the focused TextEdit.
 */
void OnScreenKeyboard::injectKey(SDLKey key, UCode c)
{
	if (!_modal) return;

	static SDL_Event ev;
	ev = {};
	ev.type = SDL_KEYDOWN;
	ev.key.keysym.sym = key;
	ev.key.keysym.unicode = c;

	SDL_PushEvent(&ev);
}

/**
 * Is the mouse over the keyboard area?
 */
bool OnScreenKeyboard::isMouseOver(int mx, int my) const
{
	if (!_visible) return false;
	const auto base(toBaseCoords(mx, my));
	return
		base.first  >= _kbX && base.first  < _kbX + KB_WIDTH &&
		base.second >= _kbY && base.second < _kbY + KB_HEIGHT;
}

/**
 * Consumes a mouse event that landed on the keyboard.
 */
void OnScreenKeyboard::handleMouse(SDL_Event *ev)
{
	if (!_visible || !ev || ev->button.button != SDL_BUTTON_LEFT) return;

	switch (ev->type)
	{
		case SDL_MOUSEBUTTONDOWN:
		{
			const auto motion(ev->motion);
			const auto base(toBaseCoords(motion.x, motion.y));
			activate(hitTest(base.first, base.second));
			break;
		}

		case SDL_MOUSEBUTTONUP: _heldKey = -1; break;

		default: break;
	}
}

/**
 * Draws the keyboard onto the screen surface.
 * Blits the cached background and per-key labels.
 * The cursor is drawn AFTER this, so it remains visible.
 */
void OnScreenKeyboard::blitTo(Screen *screen)
{
	if (!_visible || !screen) return;

	auto screenSurf(screen->getSurface());
	if (!screenSurf) return;

	// If a key is currently pressed, overwrite its face with the pressed colour
	const auto keyHeld(_heldKey >= 0 && _heldKey < TOTAL_KEYS);
	if (keyHeld)
	{
		const auto kx(keyX(_heldKey));
		const auto ky(keyY(_heldKey));
		s_background->drawRect(
			kx,     ky,     KEY_W,     KEY_H,     _keyBorderColor);
		s_background->drawRect(
			kx + 1, ky + 1, KEY_W - 2, KEY_H - 2, _keyPressedColor);
	}

	// Blit the cached background at our screen-space position
	s_background->setX(_kbX);
	s_background->setY(_kbY);
	s_background->blit(screenSurf);

	// Draw per-key labels at their screen-space position
	for (auto i{0}; i < TOTAL_KEYS; ++i)
	{
		// Label colour: normal (base) or pressed (light) shade
		const Uint8 color(i == _heldKey ? _labelPressedColor : _labelColor);
		auto& keyLabel(*s_keyLabels[i]);
		keyLabel.setColor(color);
		keyLabel.setX(_kbX + keyX(i));
		keyLabel.setY(_kbY + keyY(i));
		keyLabel.blit(screenSurf);
	}

	if (!keyHeld) return;
	// Restore the pressed key's face for next frame
	s_background->drawRect(
		keyX(_heldKey) + 1, keyY(_heldKey) + 1, KEY_W - 2, KEY_H - 2,
		_keyFaceColor);
}
} // namespace OpenXcom

#endif // __wii__
