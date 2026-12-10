#ifdef __wii__
#include "WiiPlatform.h"
#include <sys/stat.h>
#include <SDL_mixer.h>
#include <ogc/system.h>
#include <malloc.h>
#include "../Engine/Logger.h"

namespace
{
void PtrToStr(std::string& dest, const void* ptr)
{
	static constexpr char PTR_STR_SIZE = 16;
	static char ptrStr[PTR_STR_SIZE];
	if (std::snprintf(ptrStr, PTR_STR_SIZE, "%p", ptr) > 0) dest += ptrStr;
}

void LogMem(
	std::string& dst, const void* lPtr, const void* hPtr,
	const uintptr_t allocated)
{
	PtrToStr(dst, lPtr); dst += " - "; PtrToStr(dst, hPtr);
	dst += " ("; dst += allocated; dst += " KB)";
}
}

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

void logMemory(const std::string &context)
{
	// mallinfo() reports the MEM2 default heap only (MEM1 arenas are not tracked).
	// All byte fields are converted to KB for readability.
	static struct mallinfo mi;
	mi = mallinfo();
	// Average free chunk size (fragmentation indicator): a large fordblks with
	//  a high ordblks means free memory is split into small pieces, so a large
	//  allocation can still fail.
	static std::size_t avgFreeChunk;
	avgFreeChunk = mi.ordblks > 0 ? (mi.fordblks / mi.ordblks) : 0;
	// Arena bounds: SYS_GetArenaLo() tracks the dynamic MEM1 heap position,
	//  SYS_GetArenaHi() is the fixed MEM1 upper bound.
	//  SYS_GetArena2Lo() tracks the dynamic MEM2 heap position,
	//  SYS_GetArena2Hi() is the fixed MEM2 upper bound.
	//  When the heap transitions MEM1→MEM2, SYS_GetArena2Lo() jumps from
	//  its initial value to the current heap position — making the transition visible.
	static void *a1l, *a1h, *a2l, *a2h;
	static uintptr_t a1a, a2a, fake;

	a1l = SYS_GetArena1Lo(); // MEM1 allocated heap start?
	a1h = SYS_GetArena1Hi();	// MEM1 allocated heap end?
	a1a = ((uintptr_t)a1h - (uintptr_t)a1l) / 1024; // MEM1 allocated KB?
	a2l = SYS_GetArena2Lo(); // MEM2 allocated heap start?
	a2h = SYS_GetArena2Hi(); // MEM2 allocated heap end?
	a2a = ((uintptr_t)a2h - (uintptr_t)a2l) / 1024; // MEM2 allocated KB?
	fake = ((uintptr_t)a2h - (uintptr_t)a1l) / 1024; // expected uordblks value when libogc has switched malloc to MEM2

	static std::string msg;
	msg.reserve(512);
	msg.clear();
	msg += "[MEM] ";             msg += context;
	msg += ": arena=";           msg += std::to_string(mi.arena / 1024);
	msg += " KB, allocated=";    msg += std::to_string(mi.uordblks / 1024);
	msg += " KB, fake=";         msg += std::to_string(fake / 1024);
	msg += " KB, free=";         msg += std::to_string(mi.fordblks / 1024);
	msg += " KB, chunks=";       msg += std::to_string(mi.ordblks);
	msg += " KB, avgFreeChunk="; msg += std::to_string(avgFreeChunk);
	msg += " B | MEM1: ";        LogMem(msg, a1l, a1h, a1a);
	msg += " | MEM2: ";          LogMem(msg, a2l, a2h, a2a);

	// Log(LOG_INFO) << "[MEM] " << context
	// 	<< ": arena=" << (mi.arena / 1024)
	// 	<< " KB, allocated=" << (mi.uordblks / 1024)
	// 	<< " KB, fake=" << (fake / 1024)
	// 	<< " KB, free=" << (mi.fordblks / 1024)
	// 	<< " KB, chunks=" << mi.ordblks
	// 	<< ", avgFreeChunk=" << avgFreeChunk << " B"
	// 	<< " | MEM1: " << a1l << " - " << a1h << " (" << a1a << " KB)"
	// 	<< " | MEM2: " << a2l << " - " << a2h << " (" << a2a << " KB)";
}

// Hardware upscaling entry points into the patched SDL OGC backend.
// SDL_ogc_video.h is an internal SDL header (not installed publicly),
// so the exported symbols are declared here directly.
extern "C" void OGC_SetHWScale(int w, int h);
extern "C" void OGC_ResetHWScale(void);

void setHWScale(int contentW, int contentH)
{
	OGC_SetHWScale(contentW, contentH);
}

void resetHWScale()
{
	OGC_ResetHWScale();
}
}
}
#endif
