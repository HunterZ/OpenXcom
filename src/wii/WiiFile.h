#pragma once
#ifdef __wii__
#include <cstdio> // FILE
#include <string>
// <fstream> provides std::ios_base::seekdir (beg/cur/end), std::streamoff,
// std::streampos, and the full std::ifstream/std::ofstream type definitions.
//
// It is safe to include on Wii: the locale crash only occurs when
//  *constructing* an iostream object, not when the types are available. WiiFile
//  is used instead of std::ifstream/std::ofstream to avoid construction.
#include <fstream>

namespace OpenXcom
{
/// Lightweight FILE* wrapper that mirrors the std::ifstream/std::ofstream API.
///
/// Used on Wii to avoid iostream locale issues (newlib's std::locale::operator=
///  is broken).
class WiiFile
{
public:

	/// Default constructor (file not opened).
	explicit WiiFile();

	/// Opens a file for reading (default) or writing.
	explicit WiiFile(const std::string &path, const char *mode = "rb");

	/// Opens a file (mirrors std::ifstream::open).
	/// If atEnd is true, positions the read pointer at the end.
	WiiFile &open(
		const std::string &path, const char *mode = "rb", const bool atEnd = false);

	/// Closes the file.
	~WiiFile();

	/// True if the file is not open or has failed.
	bool operator!() const;

	/// True if the file is open and has not failed.
	operator bool() const;

	/// True if the file is open and has not failed.
	bool is_open() const;

	/// Closes the file.
	void close();

	/// Reads up to count bytes into buf.
	/// Returns the stream.
	/// No-ops if the file is not open.
	WiiFile &read(void *buf, const size_t count);

	/// Writes count bytes from buf.
	/// No-ops if the file is not open.
	/// Returns the stream.
	WiiFile &write(const void *buf, const size_t count);

	/// Writes a string.
	/// No-ops if the file is not open.
	/// Returns the stream.
	WiiFile &operator<<(const std::string &s);

	/// Writes a single character.
	/// No-ops if the file is not open.
	/// Returns the stream.
	WiiFile &operator<<(const char c);

	/// Writes a newline.
	/// Signature matches only std::endl parameter.
	/// No-ops if the file is not open.
	WiiFile &operator<<(std::ostream &(*)(std::ostream &));

	/// Returns the current read position, or 0 if the file is not open.
	std::ios::pos_type tellg() const;

	/// Returns the current write position, or 0 if the file is not open.
	std::ios::pos_type tellp() const
	{
		return tellg();
	}

	/// Seeks the read position.
	/// No-ops if the file is not open.
	void seekg(const std::ios::off_type offset, const std::ios_base::seekdir way);

	/// Seeks the read position relative to file start.
	/// No-ops if the file is not open.
	void seekg(const std::ios::pos_type position);

	/// Seeks the write position.
	/// No-ops if the file is not open.
	void seekp(
		const std::ios::off_type offset, const std::ios_base::seekdir way)
	{
		seekg(offset, way);
	}

	/// Seeks the write position relative to file start.
	/// No-ops if the file is not open.
	void seekp(const std::ios::pos_type position)
	{
		seekg(position);
	}

	/// Returns the next byte without advancing the position, or EOF if the file
	///  is not open.
	int peek();

	/// Returns True if the last read reached end-of-file cleanly, or False if the
	///  last read was a partial read (corrupted file).
	bool eof() const;

	/// Returns most recent number of bytes actually read from the file
	std::streamsize gcount() const;

private:

	FILE *_fp = nullptr;
	bool _failed = false;
	bool _lastReadPartial = false;
	std::streamsize _readCount = 0;
};
}

#endif
