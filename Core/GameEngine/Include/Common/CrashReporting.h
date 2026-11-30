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

#pragma once

class AsciiString;
struct _EXCEPTION_POINTERS;

// Keep this interface compatible with VC6 and tools that only use MiniDumper.
namespace CrashReporting
{
    void initialize(const AsciiString& userDirectory);
    void userDirectoryReady(const AsciiString& userDirectory);
    void captureFatal();
    void captureException(struct _EXCEPTION_POINTERS* exception);
    void shutdown();
}
