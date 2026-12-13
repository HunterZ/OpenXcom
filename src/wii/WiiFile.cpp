#ifdef __wii__
#include "../Engine/Logger.h"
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
	open(path, mode);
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
		Log(LOG_WARNING) << "::WiiFile(" << path << ", " << mode << "): Failed to open file";
		return *this;
	}
	fseek(_fp, 0, SEEK_END);
	Log(LOG_DEBUG) << "::WiiFile(" << path << ", " << mode << "): Opened file of size " << tellg();
	// seek back to beginning
	if (!atEnd) fseek(_fp, 0, SEEK_SET);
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
	_readCount = fread(buf, 1, count, _fp);
	if (count == _readCount)
	{
		_lastReadPartial = false;
	}
	else
	{
		_failed = true;
		_lastReadPartial = (_readCount > 0);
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
	const auto c(fgetc(_fp));
	if (c != EOF) fseek(_fp, -1, SEEK_CUR);
	return c;
}

bool WiiFile::eof() const
{
	return is_open() ? !_lastReadPartial : true;
}

std::streamsize WiiFile::gcount() const
{
	return _readCount;
}
}
#endif
