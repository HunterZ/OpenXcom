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
	// Strip the filename so only the directory is stored.
	// argv[0] is the full path to the executable (e.g. "/dev/hdd/apps/openxcom/boot.dol"),
	// but getExeFolder() and getHome() expect just the directory.
	const auto pos{path.find_last_of('/')};
	_exePath = std::string::npos == pos ? "./" : path.substr(0, pos + 1);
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
