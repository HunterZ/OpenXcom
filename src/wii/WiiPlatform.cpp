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
