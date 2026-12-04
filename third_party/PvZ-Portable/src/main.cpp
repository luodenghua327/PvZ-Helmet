/*
 * Copyright (C) 2026 Zhou Qiankang <wszqkzqk@qq.com>
 *
 * SPDX-License-Identifier: LGPL-3.0-or-later
 *
 * This file is part of PvZ-Portable.
 *
 * PvZ-Portable is free software: you can redistribute it and/or modify
 * it under the terms of the GNU Lesser General Public License as published by
 * the Free Software Foundation, either version 3 of the License, or
 * (at your option) any later version.
 *
 * PvZ-Portable is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE. See the
 * GNU Lesser General Public License for more details.
 *
 * You should have received a copy of the GNU Lesser General Public License
 * along with PvZ-Portable. If not, see <https://www.gnu.org/licenses/>.
 */

#include "LawnApp.h"
#include "Resources.h"
#include "ModConfig.h"
#include "PvzpLib/PvzpStringFile.h"
#include <SDL3/SDL.h>
#include <SDL3/SDL_main.h>
using namespace Sexy;

#ifdef _WIN32
#ifndef _WIN32_WINNT
#define _WIN32_WINNT 0x0A00
#endif
#include <windows.h>
#include <dbghelp.h>
#include <cstdio>

extern "C" __declspec(dllimport) unsigned short __stdcall RtlCaptureStackBackTrace(
	unsigned long FramesToSkip, unsigned long FramesToCapture, void** BackTrace, unsigned long* BackTraceHash);

static LONG WINAPI PvzModCrashHandler(EXCEPTION_POINTERS* theException)
{
	static bool sSymReady = false;
	if (!sSymReady)
	{
		SymSetOptions(SYMOPT_UNDNAME | SYMOPT_DEFERRED_LOADS);
		SymInitialize(GetCurrentProcess(), nullptr, TRUE);
		sSymReady = true;
	}

	FILE* aFile = nullptr;
	fopen_s(&aFile, "D:\\PvZModified\\build\\logs\\crash_stack.txt", "w");
	if (aFile == nullptr)
	{
		return EXCEPTION_EXECUTE_HANDLER;
	}

	HMODULE aModule = GetModuleHandleW(nullptr);
	const unsigned long long aBase = reinterpret_cast<unsigned long long>(aModule);
	std::fprintf(aFile, "code=0x%08x address=%p base=%p offset=0x%llx\n",
		theException->ExceptionRecord->ExceptionCode,
		theException->ExceptionRecord->ExceptionAddress,
		aModule,
		reinterpret_cast<unsigned long long>(theException->ExceptionRecord->ExceptionAddress) - aBase);

	void* aStack[64];
	USHORT aCount = CaptureStackBackTrace(0, 64, aStack, nullptr);
	for (USHORT i = 0; i < aCount; ++i)
	{
		char aBuffer[sizeof(SYMBOL_INFO) + MAX_SYM_NAME] = {};
		SYMBOL_INFO* aSymbol = reinterpret_cast<SYMBOL_INFO*>(aBuffer);
		aSymbol->SizeOfStruct = sizeof(SYMBOL_INFO);
		aSymbol->MaxNameLen = MAX_SYM_NAME;
		DWORD64 aDisplacement = 0;
		const unsigned long long aOffset = reinterpret_cast<unsigned long long>(aStack[i]) - aBase;
		if (SymFromAddr(GetCurrentProcess(), reinterpret_cast<DWORD64>(aStack[i]), &aDisplacement, aSymbol))
		{
			std::fprintf(aFile, "#%02u +0x%llx %s+0x%llx\n", i, aOffset, aSymbol->Name,
				static_cast<unsigned long long>(aDisplacement));
		}
		else
		{
			std::fprintf(aFile, "#%02u +0x%llx %p\n", i, aOffset, aStack[i]);
		}
	}

	std::fclose(aFile);
	return EXCEPTION_EXECUTE_HANDLER;
}
#endif

#ifdef __SWITCH__
#include <switch.h>
#endif

#ifdef __EMSCRIPTEN__
#include <emscripten.h>
#endif

int main(int argc, char** argv)
{
#ifdef _WIN32
	SetUnhandledExceptionFilter(PvzModCrashHandler);
#endif

#ifdef __SWITCH__
	consoleDebugInit(debugDevice_SVC);
#endif

	PvzpStringListSetColors(gLawnStringFormats, gLawnStringFormatCount);
	gExtractResourcesByName = Sexy::ExtractResourcesByName;
	gLawnApp = new LawnApp();
	gLawnApp->SetArgs(argc, argv);
	gLawnApp->Init();
	ModConfig::LogSummary();
	if (SDL_getenv("PVZ_MOD_WINDOWED") != nullptr)
	{
		gLawnApp->SwitchScreenMode(true, gLawnApp->Is3DAccelerated());
	}
	gLawnApp->Start();
#ifndef __EMSCRIPTEN__
	gLawnApp->Shutdown();
	delete gLawnApp;
	gLawnApp = nullptr;
	SDL_Quit();
#endif

	return 0;
};
