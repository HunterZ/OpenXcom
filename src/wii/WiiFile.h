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
#include <cstdio>
#include <string>
// <fstream> provides std::ios_base::seekdir (beg/cur/end), std::streamoff,
// std::streampos, and the full std::ifstream/std::ofstream type definitions.
// It is safe to include on Wii: the locale crash only occurs when *constructing*
// an iostream object, not when the types are available. WiiFile is used instead
// of std::ifstream/std::ofstream to avoid construction.
#include <fstream>

namespace OpenXcom
{

/**
 * Lightweight FILE* wrapper that mirrors the std::ifstream/std::ofstream API.
 * Used on Wii to avoid iostream locale issues (newlib's std::locale::operator= is broken).
 */
class WiiFile
{
public:
	// Seek constants (match std::ios values)
	enum { beg = SEEK_SET, cur = SEEK_CUR, end = SEEK_END };

	/// Default constructor (file not opened).
	WiiFile();

	/// Opens a file for reading (default) or writing.
	WiiFile(const char *path, const char *mode = "rb");

	/// Opens a file for reading (default) or writing.
	WiiFile(const std::string &path, const char *mode = "rb");

	/// Opens a file (mirrors std::ifstream::open).
	/// If atEnd is true, positions the read pointer at the end (mirrors std::ifstream::ate).
	WiiFile &open(const char *path, const char *mode = "rb", bool atEnd = false);

	/// Closes the file.
	~WiiFile();

	/// True if the file is not open or has failed.
	bool operator!() const;

	/// True if the file is open and has not failed.
	operator bool() const;

	/// True if the file is open and has not failed (mirrors std::ifstream::is_open).
	bool is_open() const;

	/// Closes the file.
	void close();

	/// Reads up to count bytes into buf. Returns the stream (mirrors std::ifstream::read).
	/// No-ops if the file is not open.
	WiiFile &read(void *buf, size_t count);

	/// Writes count bytes from buf. Returns the stream (mirrors std::ofstream::write).
	/// No-ops if the file is not open.
	WiiFile &write(const void *buf, size_t count);

	/// Writes a string. Returns the stream (mirrors std::ofstream::operator<<).
	/// No-ops if the file is not open.
	WiiFile &operator<<(const std::string &s);

	/// Writes a single character. Returns the stream (mirrors std::ofstream::operator<<(char)).
	/// No-ops if the file is not open.
	WiiFile &operator<<(char c);

	/// Returns the current read position. Returns 0 if the file is not open.
	long tellg() const;

	/// Returns the current write position. Returns 0 if the file is not open.
	long tellp() const;

	/// Seeks the read position. No-ops if the file is not open.
	void seekg(long offset, int whence = SEEK_SET);

	/// Seeks the write position. No-ops if the file is not open.
	void seekp(long offset, int whence = SEEK_SET);

	/// Returns the next byte without advancing the position. Returns EOF if the file is not open.
	int peek();

private:
	FILE *_fp;
	bool _failed;
};

}
#endif
