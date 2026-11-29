#ifdef __wii__
#include "WiiFile.h"

namespace
{
// std::ios_base::seekdir values are not guaranteed equivalent to SEEK_*, so use
//  a converter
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

WiiFile::WiiFile(const std::string &path, const char *mode)
{
	_fp = fopen(path.c_str(), mode);
	if (!_fp) _failed = true;
}

WiiFile &WiiFile::open(
	const std::string &path, const char *mode, const bool atEnd)
{
	close();
	_failed = false;
	_fp = fopen(path.c_str(), mode);
	if (!_fp)
	{
		_failed = true;
		return *this;
	}
	if (atEnd)
	{
		fseek(_fp, 0, SEEK_END);
	}
	return *this;
}

WiiFile::~WiiFile()
{
	close();
}

bool WiiFile::operator!() const
{
	return _failed;
}

WiiFile::operator bool() const
{
	return !_failed;
}

bool WiiFile::is_open() const
{
	return _fp && !_failed;
}

void WiiFile::close()
{
	if (!_fp) return;
	if (fclose(_fp) != 0)	_failed = true;
	_fp = nullptr;
}

WiiFile &WiiFile::read(void *buf, const size_t count)
{
	if (!is_open())
	{
		_failed = true;
		return *this;
	}
	const size_t got = fread(buf, 1, count, _fp);
	if (got == count)
	{
		_lastReadPartial = false;
	}
	else
	{
		_failed = true;
		_lastReadPartial = (got > 0);
	}
	return *this;
}

WiiFile &WiiFile::write(const void *buf, const size_t count)
{
	if (!is_open() || fwrite(buf, 1, count, _fp) != count) _failed = true;
	return *this;
}

WiiFile &WiiFile::operator<<(const std::string &s)
{
	if (!is_open() || fwrite(s.c_str(), 1, s.size(), _fp) != s.size())
	{
		_failed = true;
	}
	return *this;
}

WiiFile &WiiFile::operator<<(const char c)
{
	if (!is_open() || fwrite(&c, 1, 1, _fp) != 1) _failed = true;
	return *this;
}

WiiFile &WiiFile::operator<<(std::ostream &(*)(std::ostream &))
{
	static constexpr char nl{'\n'};
	if (is_open() && fwrite(&nl, 1, 1, _fp) == 1)
	{
		fflush(_fp);
	}
	else
	{
		_failed = true;
	}
	return *this;
}

std::ios::pos_type WiiFile::tellg() const
{
	return is_open() ? ftell(_fp) : 0;
}

void WiiFile::seekg(
	const std::ios::off_type offset, const std::ios_base::seekdir way)
{
	if (is_open()) fseek(_fp, offset, SeekdirToInt(way));
}

void WiiFile::seekg(const std::ios::pos_type position)
{
	seekg(position, std::ios_base::beg);
}

int WiiFile::peek()
{
	if (!is_open()) return EOF;
	int c = fgetc(_fp);
	if (c != EOF)
		fseek(_fp, -1, SEEK_CUR);
	return c;
}

bool WiiFile::eof() const
{
	return is_open() ? !_lastReadPartial : true;
}
}
#endif
