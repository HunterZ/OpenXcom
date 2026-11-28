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
#include "WiiFile.h"

namespace OpenXcom
{

WiiFile::WiiFile() : _fp(0), _failed(false)
{
}

WiiFile::WiiFile(const char *path, const char *mode) : _fp(0), _failed(false)
{
	_fp = fopen(path, mode);
	if (!_fp) _failed = true;
}

WiiFile::WiiFile(const std::string &path, const char *mode) : _fp(0), _failed(false)
{
	_fp = fopen(path.c_str(), mode);
	if (!_fp) _failed = true;
}

WiiFile &WiiFile::open(const char *path, const char *mode, bool atEnd)
{
	close();
	_failed = false;
	_fp = fopen(path, mode);
	if (!_fp) _failed = true;
	else if (atEnd) fseek(_fp, 0, SEEK_END);
	return *this;
}

WiiFile::~WiiFile()
{
	close();
}

bool WiiFile::operator!() const
{
	return _fp == 0 || _failed;
}

WiiFile::operator bool() const
{
	return _fp != 0 && !_failed;
}

bool WiiFile::is_open() const
{
	return _fp != 0 && !_failed;
}

void WiiFile::close()
{
	if (_fp)
	{
		fclose(_fp);
		_fp = 0;
	}
}

WiiFile &WiiFile::read(void *buf, size_t count)
{
	if (!_fp) { _failed = true; return *this; }
	if (fread(buf, 1, count, _fp) != count)
		_failed = true;
	return *this;
}

WiiFile &WiiFile::write(const void *buf, size_t count)
{
	if (!_fp) { _failed = true; return *this; }
	if (fwrite(buf, 1, count, _fp) != count)
		_failed = true;
	return *this;
}

WiiFile &WiiFile::operator<<(const std::string &s)
{
	if (!_fp) { _failed = true; return *this; }
	if (fwrite(s.c_str(), 1, s.size(), _fp) != s.size())
		_failed = true;
	return *this;
}

WiiFile &WiiFile::operator<<(char c)
{
	if (!_fp) { _failed = true; return *this; }
	if (fwrite(&c, 1, 1, _fp) != 1)
		_failed = true;
	return *this;
}

long WiiFile::tellg() const
{
	if (!_fp) return 0;
	return ftell(_fp);
}

long WiiFile::tellp() const
{
	if (!_fp) return 0;
	return ftell(_fp);
}

void WiiFile::seekg(long offset, int whence)
{
	if (_fp) fseek(_fp, offset, whence);
}

void WiiFile::seekp(long offset, int whence)
{
	if (_fp) fseek(_fp, offset, whence);
}

int WiiFile::peek()
{
	if (!_fp) return EOF;
	int c = fgetc(_fp);
	if (c != EOF)
		fseek(_fp, -1, SEEK_CUR);
	return c;
}

}
#endif
