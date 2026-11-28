#ifdef __wii__
#include "WiiPlatform.h"
#include <cstdio>

namespace OpenXcom
{
namespace WiiPlatform
{
static std::string _exePath;

void setExePath(const std::string &path)
{
	_exePath = path;
}

const std::string &getExePath()
{
	return _exePath;
}

std::string readFile(const std::string &path)
{
	std::string data;
	FILE *fp = fopen(path.c_str(), "rb");
	if (fp)
	{
		fseek(fp, 0, SEEK_END);
		long size = ftell(fp);
		fseek(fp, 0, SEEK_SET);
		if (size > 0)
		{
			data.resize((size_t)size);
			if (fread(&data[0], 1, (size_t)size, fp) != (size_t)size)
			{
				data.clear();
			}
		}
		fclose(fp);
	}
	return data;
}

bool readBinaryFile(const std::string &path, std::vector<char> &data)
{
	FILE *fp = fopen(path.c_str(), "rb");
	if (!fp)
	{
		return false;
	}
	fseek(fp, 0, SEEK_END);
	long size = ftell(fp);
	fseek(fp, 0, SEEK_SET);
	if (size <= 0)
	{
		fclose(fp);
		return false;
	}
	data.resize((size_t)size);
	if (fread(&data[0], 1, (size_t)size, fp) != (size_t)size)
	{
		data.clear();
		fclose(fp);
		return false;
	}
	fclose(fp);
	return true;
}
}
}
#endif
