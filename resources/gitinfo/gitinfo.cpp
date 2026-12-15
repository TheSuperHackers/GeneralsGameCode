/*
**	Command & Conquer Generals Zero Hour(tm)
**	Copyright 2025 TheSuperHackers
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
#include "gitinfo.h"
#include "gitinfo_values.h"

const char GitSHA1[] = GITINFO_SHA1;
const char GitShortSHA1[] = GITINFO_SHORT_SHA1;
const char GitCommitDate[] = GITINFO_COMMIT_DATE;
const char GitCommitAuthorName[] = GITINFO_AUTHOR_NAME;
const char GitTag[] = GITINFO_TAG;
time_t GitCommitTimeStamp = GITINFO_COMMIT_TSTAMP;
bool GitUncommittedChanges = GITINFO_IS_DIRTY;
bool GitHaveInfo = GITINFO_HAVE_INFO;
int GitRevision = GITINFO_REVISION;
