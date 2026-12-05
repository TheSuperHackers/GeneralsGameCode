/*
**	Command & Conquer Generals Zero Hour(tm)
**	Copyright 2026 TheSuperHackers
**
**	This program is free software: you can redistribute it and/or modify
**	it under the terms of the GNU General Public License as published by
**	the Free Software Foundation, either version 3 of the License, or
**	(at your option) any later version.
**
**	This program is distributed in the hope that it will be useful,
**	but WITHOUT ANY WARRANTY; without even the implied warranty of
**	MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
**	GNU General Public License for more details.
**
**	You should have received a copy of the GNU General Public License
**	along with this program.  If not, see <http://www.gnu.org/licenses/>.
*/

#include "ICU/IcuLoader.h"

#if defined(RTS_ICU_DYNAMIC)

#include <windows.h>

#include <Utility/lazy_static.h>
#include <Utility/stringex.h>
#include <stdlib.h>
#include <wchar.h>

namespace
{

typedef IcuLoader::Char* (__cdecl* StrFromUtf8)(IcuLoader::Char*, int, int*, const char*, int, IcuLoader::ErrorCode*);
typedef char* (__cdecl* StrToUtf8WithSub)(char*, int, int*, const IcuLoader::Char*, int,
	IcuLoader::Char32, int*, IcuLoader::ErrorCode*);
typedef int (__cdecl* ShapeArabic)(const IcuLoader::Char*, int, IcuLoader::Char*, int, unsigned int, IcuLoader::ErrorCode*);

struct UBiDi;
typedef UBiDi* (__cdecl* BidiOpen)();
typedef void (__cdecl* BidiClose)(UBiDi*);
typedef void (__cdecl* BidiSetPara)(UBiDi*, const IcuLoader::Char*, int, IcuLoader::Level, IcuLoader::Level*,
	IcuLoader::ErrorCode*);
typedef void (__cdecl* BidiSetLine)(const UBiDi*, int, int, UBiDi*, IcuLoader::ErrorCode*);
typedef void (__cdecl* BidiSetReorderingOptions)(UBiDi*, unsigned int);
typedef IcuLoader::Level (__cdecl* BidiGetParaLevel)(const UBiDi*);
typedef int (__cdecl* BidiGetResultLength)(const UBiDi*, IcuLoader::ErrorCode*);
typedef int (__cdecl* BidiWriteReordered)(UBiDi*, IcuLoader::Char*, int, unsigned short, IcuLoader::ErrorCode*);
typedef void (__cdecl* BidiGetVisualMap)(UBiDi*, int*, IcuLoader::ErrorCode*);

bool LoadAttempted = false;
HMODULE Module = nullptr;
StrFromUtf8 FromUtf8 = nullptr;
StrToUtf8WithSub ToUtf8WithSub = nullptr;
ShapeArabic Shape = nullptr;
BidiOpen Open = nullptr;
BidiClose Close = nullptr;
BidiSetPara SetPara = nullptr;
BidiSetLine SetLine = nullptr;
BidiSetReorderingOptions SetReorderingOptions = nullptr;
BidiGetParaLevel GetParaLevel = nullptr;
BidiGetResultLength GetResultLength = nullptr;
BidiWriteReordered WriteReordered = nullptr;
BidiGetVisualMap GetVisualMap = nullptr;

class CriticalSection
{
public:
	CriticalSection()
	{
		InitializeCriticalSection(&m_criticalSection);
		atexit(IcuLoader::unload);
	}

	void lock() { EnterCriticalSection(&m_criticalSection); }
	void unlock() { LeaveCriticalSection(&m_criticalSection); }

private:
	CRITICAL_SECTION m_criticalSection;
};

// Usable before global constructors and throughout static destruction, including on VC6.
lazy_static<CriticalSection> Lock;

class LoaderLock
{
public:
	LoaderLock()
	{
		Lock.get().lock();
	}

	~LoaderLock()
	{
		Lock.get().unlock();
	}

private:
	LoaderLock(const LoaderLock&);
	LoaderLock& operator=(const LoaderLock&);
};

void freeResources()
{
	if (Module != nullptr)
	{
		FreeLibrary(Module);
		Module = nullptr;
	}

	FromUtf8 = nullptr;
	ToUtf8WithSub = nullptr;
	Shape = nullptr;
	Open = nullptr;
	Close = nullptr;
	SetPara = nullptr;
	SetLine = nullptr;
	SetReorderingOptions = nullptr;
	GetParaLevel = nullptr;
	GetResultLength = nullptr;
	WriteReordered = nullptr;
	GetVisualMap = nullptr;
}

// Loads the DLL at path and resolves its exports, or leaves nothing loaded.
bool loadModule(const wchar_t* path)
{
	Module = LoadLibraryW(path);
	if (Module == nullptr)
	{
		return false;
	}

	FromUtf8 = reinterpret_cast<StrFromUtf8>(GetProcAddress(Module, "u_strFromUTF8"));
	ToUtf8WithSub = reinterpret_cast<StrToUtf8WithSub>(GetProcAddress(Module, "u_strToUTF8WithSub"));
	Shape = reinterpret_cast<ShapeArabic>(GetProcAddress(Module, "u_shapeArabic"));
	Open = reinterpret_cast<BidiOpen>(GetProcAddress(Module, "ubidi_open"));
	Close = reinterpret_cast<BidiClose>(GetProcAddress(Module, "ubidi_close"));
	SetPara = reinterpret_cast<BidiSetPara>(GetProcAddress(Module, "ubidi_setPara"));
	SetLine = reinterpret_cast<BidiSetLine>(GetProcAddress(Module, "ubidi_setLine"));
	SetReorderingOptions = reinterpret_cast<BidiSetReorderingOptions>(GetProcAddress(Module, "ubidi_setReorderingOptions"));
	GetParaLevel = reinterpret_cast<BidiGetParaLevel>(GetProcAddress(Module, "ubidi_getParaLevel"));
	GetResultLength = reinterpret_cast<BidiGetResultLength>(GetProcAddress(Module, "ubidi_getResultLength"));
	WriteReordered = reinterpret_cast<BidiWriteReordered>(GetProcAddress(Module, "ubidi_writeReordered"));
	GetVisualMap = reinterpret_cast<BidiGetVisualMap>(GetProcAddress(Module, "ubidi_getVisualMap"));

	// Every icu.dll since Windows 10 1903 has all of these.
	if (FromUtf8 == nullptr || ToUtf8WithSub == nullptr || Shape == nullptr || Open == nullptr || Close == nullptr
		|| SetPara == nullptr || SetLine == nullptr || SetReorderingOptions == nullptr || GetParaLevel == nullptr
		|| GetResultLength == nullptr || WriteReordered == nullptr || GetVisualMap == nullptr)
	{
		freeResources();
		return false;
	}

	return true;
}

// The caller holds the critical section across loading and the ICU call.
bool load()
{
	if (LoadAttempted)
	{
		return Module != nullptr;
	}

	LoadAttempted = true;

	// Use absolute paths so -setCwd and PATH cannot supply an unexpected DLL.
	// Wide paths also allow app-local ICU in non-ASCII installation directories.
	// An app-local icu.dll without the exports falls through to the system one.
	wchar_t path[MAX_PATH];
	const DWORD length = GetModuleFileNameW(nullptr, path, MAX_PATH);
	if (length > 0 && length < MAX_PATH)
	{
		wchar_t* separator = wcsrchr(path, L'\\');
		if (separator != nullptr)
		{
			separator[1] = L'\0';
			if (wcslcat(path, L"icu.dll", MAX_PATH) < MAX_PATH && loadModule(path))
			{
				return true;
			}
		}
	}

	const UINT systemLength = GetSystemDirectoryW(path, MAX_PATH);
	if (systemLength > 0 && systemLength < MAX_PATH && wcslcat(path, L"\\icu.dll", MAX_PATH) < MAX_PATH)
	{
		return loadModule(path);
	}

	return false;
}

} // namespace

void IcuLoader::unload()
{
	LoaderLock lock;
	freeResources();
	LoadAttempted = false;
}

bool IcuLoader::fromUtf8(Char* dest, int capacity, int* length, const char* src, int srcLength, ErrorCode* error)
{
	LoaderLock lock;
	if (!load())
	{
		return false;
	}

	FromUtf8(dest, capacity, length, src, srcLength, error);
	return true;
}

bool IcuLoader::toUtf8WithSub(char* dest, int capacity, int* length, const Char* src, int srcLength,
	Char32 substitution, int* substitutions, ErrorCode* error)
{
	LoaderLock lock;
	if (!load())
	{
		return false;
	}

	ToUtf8WithSub(dest, capacity, length, src, srcLength, substitution, substitutions, error);
	return true;
}

bool IcuLoader::shapeArabic(const Char* src, int srcLength, Char* dest, int capacity, unsigned int options,
	int* length, ErrorCode* error)
{
	LoaderLock lock;
	if (!load())
	{
		return false;
	}

	*length = Shape(src, srcLength, dest, capacity, options, error);
	return true;
}

bool IcuLoader::bidi(const Char* text, int length, Level* level, unsigned int reorderingOptions, int lineStart,
	int lineLength, int* resultLength, Char* dest, unsigned short writeOptions, int* visualMap, ErrorCode* error)
{
	LoaderLock lock;
	if (!load())
	{
		return false;
	}

	UBiDi* paragraph = Open();
	if (paragraph == nullptr)
	{
		return false;
	}

	SetReorderingOptions(paragraph, reorderingOptions);
	SetPara(paragraph, text, length, *level, nullptr, error);
	if (*error <= 0)
	{
		*level = GetParaLevel(paragraph);
	}

	bool opened = true;
	if (resultLength != nullptr)
	{
		UBiDi* line = Open();
		opened = line != nullptr;
		if (opened)
		{
			SetLine(paragraph, lineStart, lineStart + lineLength, line, error);
			*resultLength = GetResultLength(line, error);
			if (dest != nullptr)
			{
				WriteReordered(line, dest, lineLength, writeOptions, error);
			}

			if (visualMap != nullptr)
			{
				GetVisualMap(line, visualMap, error);
			}

			Close(line);
		}
	}

	Close(paragraph);
	return opened;
}

#endif
