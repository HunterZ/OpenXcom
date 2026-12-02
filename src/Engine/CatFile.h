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
#include "../wii/WiiFile.h"
#include <string>
#else
#include <fstream>
#endif

namespace OpenXcom
{

/**
 * Subclass of std::ifstream (Wii: WiiFile) to handle CAT files
 */
#ifdef __wii__
class CatFile : protected WiiFile
#else
class CatFile : protected std::ifstream
#endif
{
private:
	unsigned int _amount, *_offset, *_size;
#ifdef __wii__
	std::string _path;
#endif
public:
	/// Creates a CAT file stream.
	CatFile(const char *path);
	/// Cleans up the stream.
	~CatFile();
	/// Inherit operator.
	bool operator !() const
	{
#ifdef __wii__
		return WiiFile::operator!();
#else
		return std::ifstream::operator!();
#endif
	}
	/// Get amount of objects.
	int getAmount() const
	{
		return _amount;
	}
	/// Get object size.
	unsigned int getObjectSize(unsigned int i) const
	{
		return (i < _amount) ? _size[i] : 0;
	}
	/// Load an object into memory.
	char *load(unsigned int i, bool name = false);
};

}
