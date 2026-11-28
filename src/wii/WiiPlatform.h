#pragma once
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
}
}
#endif
