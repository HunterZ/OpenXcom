#pragma once
#ifdef __wii__
#include <string>
#include <vector>

namespace OpenXcom
{
namespace WiiPlatform
{
	/// Sets the executable path (from argv[0]) for platforms that need it.
	void setExePath(const std::string &path);

	/// Returns the executable path (set from argv[0]).
	const std::string &getExePath();

	/// Reads a text file into a string (Wii: avoids iostream locale issues).
	std::string readFile(const std::string &path);

	/// Reads a binary file into a vector (Wii: avoids iostream locale issues).
	bool readBinaryFile(const std::string &path, std::vector<char> &data);

	/// Logs current heap memory state (arena, allocated, free) with a context label.
	void logMemory(const std::string &context);

	/// Enables hardware bilinear upscaling: the w x h content surface is
	/// uploaded at native resolution and scaled by the GX GPU (2-tap linear)
	/// to the full 480p content area (640x400 ortho quad, centered).
	/// Call before rendering a frame whose content is smaller than the display
	/// content area. 8bpp (CI8) only.
	void setHWScale(int contentW, int contentH);

	/// Restores full-screen 1:1 rendering (no hardware scaling).
	void resetHWScale();
}
}
#endif
