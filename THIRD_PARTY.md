# Third-party code

The game contains open-source libraries. This repository has decompiled or rebuilt versions of them, or scripts that recreate the game's changed versions from
the public releases. Their licences:

## json-framework (SBJson) 2.2, in `matching/json/` and `src/lib/`

Copyright (C) 2007-2009 Stig Brautaset. All rights reserved.

Redistribution and use in source and binary forms, with or without modification, are permitted provided that the following conditions are met:

- Redistributions of source code must retain the above copyright notice, this list of conditions and the following disclaimer.
- Redistributions in binary form must reproduce the above copyright notice, this list of conditions and the following disclaimer in the documentation
  and/or other materials provided with the distribution.
- Neither the name of the author nor the names of its contributors may be used to endorse or promote products derived from this software without specific
  prior written permission.

THIS SOFTWARE IS PROVIDED BY THE COPYRIGHT HOLDERS AND CONTRIBUTORS "AS IS" AND ANY EXPRESS OR IMPLIED WARRANTIES, INCLUDING, BUT NOT LIMITED TO, THE IMPLIED
WARRANTIES OF MERCHANTABILITY AND FITNESS FOR A PARTICULAR PURPOSE ARE DISCLAIMED. IN NO EVENT SHALL THE COPYRIGHT OWNER OR CONTRIBUTORS BE LIABLE FOR ANY
DIRECT, INDIRECT, INCIDENTAL, SPECIAL, EXEMPLARY, OR CONSEQUENTIAL DAMAGES (INCLUDING, BUT NOT LIMITED TO, PROCUREMENT OF SUBSTITUTE GOODS OR SERVICES; LOSS
OF USE, DATA, OR PROFITS; OR BUSINESS INTERRUPTION) HOWEVER CAUSED AND ON ANY THEORY OF LIABILITY, WHETHER IN CONTRACT, STRICT LIABILITY, OR TORT (INCLUDING
NEGLIGENCE OR OTHERWISE) ARISING IN ANY WAY OUT OF THE USE OF THIS SOFTWARE, EVEN IF ADVISED OF THE POSSIBILITY OF SUCH DAMAGE.

## TinyXML and zlib, in `src/lib/`, `tools/matching/engine_tinyxml.py` and `tools/matching/engine_zlib.py`

TinyXML: original code (2.0 and earlier) copyright (c) 2000-2006 Lee Thomason. zlib: copyright (C) 1995-2005 Jean-loup Gailly and Mark Adler. The versions here
are changed. Both use the same terms:

This software is provided 'as-is', without any express or implied warranty. In no event will the authors be held liable for any damages arising from the use of
this software.

Permission is granted to anyone to use this software for any purpose, including commercial applications, and to alter it and redistribute it freely, subject to
the following restrictions:

1. The origin of this software must not be misrepresented; you must not claim that you wrote the original software. If you use this software in a product, an
   acknowledgment in the product documentation would be appreciated but is not required.
2. Altered source versions must be plainly marked as such, and must not be misrepresented as being the original software.
3. This notice may not be removed or altered from any source distribution.

## qsort, in `tools/matching/mac_qsort.c`

A rewritten version of the C library's `qsort`. Copyright (c) 1992, 1993 The Regents of the University of California. All rights reserved.

It is under the same three conditions and disclaimer as json-framework above, with the University and its contributors in place of the author.

## Not included

Apple's GCC sources and the iOS SDK are downloaded or supplied by you, and are never part of this repository.
