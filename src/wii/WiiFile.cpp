#ifdef __wii__
#include "WiiFile.h"

namespace
{
// std::ios_base::seekdir values are not guaranteed equivalent to SEEK_*, so use
//  a constexpr converter
constexpr int SeekdirToInt(const std::ios_base::seekdir way)
{
	return
		std::ios_base::beg == way ? SEEK_SET :
		std::ios_base::cur == way ? SEEK_CUR :
		std::ios_base::end == way ? SEEK_END :
		                            SEEK_SET;
}
}

namespace OpenXcom
{
WiiFile::WiiFile() = default;

WiiFile::WiiFile(const char *path, const char *mode)
{
	_fp = fopen(path, mode);
	if (!_fp) _failed = true;
}

WiiFile::WiiFile(const std::string &path, const char *mode)
{
	_fp = fopen(path.c_str(), mode);
	if (!_fp) _failed = true;
}

WiiFile &WiiFile::open(const char *path, const char *mode, const bool atEnd)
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
	return _fp == nullptr || _failed;
}

WiiFile::operator bool() const
{
	return _fp != nullptr && !_failed;
}

bool WiiFile::is_open() const
{
	return _fp != nullptr && !_failed;
}

void WiiFile::close()
{
	if (_fp)
	{
		fclose(_fp);
		_fp = nullptr;
	}
}

WiiFile &WiiFile::read(void *buf, const size_t count)
{
	if (!_fp) { _failed = true; return *this; }
	const size_t got = fread(buf, 1, count, _fp);
	if (got != count)
	{
		_failed = true;
		_lastReadPartial = (got > 0);
	}
	else
	{
		_lastReadPartial = false;
	}
	return *this;
}

WiiFile &WiiFile::write(const void *buf, const size_t count)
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

WiiFile &WiiFile::operator<<(const char c)
{
	if (!_fp) { _failed = true; return *this; }
	if (fwrite(&c, 1, 1, _fp) != 1)
		_failed = true;
	return *this;
}

WiiFile &WiiFile::operator<<(std::ostream &(*)(std::ostream &))
{
	if (!_fp) { _failed = true; return *this; }
	const char nl = '\n';
	if (fwrite(&nl, 1, 1, _fp) != 1)
		_failed = true;
	fflush(_fp);
	return *this;
}

std::ios::pos_type WiiFile::tellg() const
{
	if (!_fp) return 0;
	return ftell(_fp);
}

std::ios::pos_type WiiFile::tellp() const
{
	if (!_fp) return 0;
	return ftell(_fp);
}

void WiiFile::seekg(const std::ios::off_type offset, const std::ios_base::seekdir way)
{
	if (_fp) fseek(_fp, offset, SeekdirToInt(way));
}

void WiiFile::seekg(const std::ios::pos_type position)
{
	seekg(position, std::ios_base::beg);
}

void WiiFile::seekp(const std::ios::off_type offset, const std::ios_base::seekdir way)
{
	if (_fp) fseek(_fp, offset, SeekdirToInt(way));
}

void WiiFile::seekp(const std::ios::pos_type position)
{
	seekp(position, std::ios_base::beg);
}

int WiiFile::peek()
{
	if (!_fp) return EOF;
	int c = fgetc(_fp);
	if (c != EOF)
		fseek(_fp, -1, SEEK_CUR);
	return c;
}

bool WiiFile::eof() const
{
	if (!_fp) return true;
	return !_lastReadPartial;
}
}
#endif
